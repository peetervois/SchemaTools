<?php

require_once __DIR__ . '/Iterator.php';
require_once __DIR__ . '/Flaterator.php';

/** Encode a PHP message structure using a generated flat schema. */
function encode_message(array &$schema, array $data, int $capacity = 4096, bool $strict = false, ?callable $error_cb = null): string
{
    if ($capacity <= 0) {
        throw new InvalidArgumentException('Output capacity must be positive');
    }
    $iter = new \Tauria\Schematools\Iterator($capacity, $error_cb, $strict);
    $iter->next();
    $schemaFlat = encoder_schema_flaterator($schema, $error_cb, $strict);
    encode_message_scope($iter, $schemaFlat, $data, true);
    $message = $iter->message();
    $scan = new \Tauria\Schematools\Iterator($message);
    while ($scan->next()) {
    }
    if ($scan->is_ok() && $scan->is_end()) {
        return substr($message, 0, $scan->idx() + 1);
    }
    return $message;
}

/** Create the schema-only flaterator used to resolve names without a message. */
function encoder_schema_flaterator(array &$schema, ?callable $error_cb = null, bool $strict = false): \Tauria\Schematools\Flaterator
{
    $message = null;
    $flat = new \Tauria\Schematools\Flaterator($schema, $message, $error_cb, $strict);
    $property = new \ReflectionProperty(\Tauria\Schematools\Flaterator::class, 'p_iter');
    $property->setAccessible(true);
    $property->setValue($flat, null);
    return $flat;
}

function encode_message_scope(\Tauria\Schematools\Iterator $iter, \Tauria\Schematools\Flaterator $scope, array $data, bool $variadic): void
{
    $active_sequence = null;
    if ($variadic) {
        if (! array_is_list($data)) { throw new InvalidArgumentException('Variadic scope requires an indexed array'); }
        foreach ($data as $item) {
            if (is_string($item)) {
                encode_message_entry($iter, $scope, $item, true, true, $active_sequence);
            } elseif (is_array($item) && count($item) === 1) {
                $name = (string)array_key_first($item);
                encode_message_entry($iter, $scope, $name, $item[$name], true, $active_sequence);
            } else {
                throw new InvalidArgumentException('Variadic items must be flag names or one-entry arrays');
            }
        }
        return;
    }
    foreach ($data as $name => $value) {
        encode_message_entry($iter, $scope, (string)$name, $value, false, $active_sequence);
    }
}

/** Write one native member; TL(0) preserves adjacent variadic runs of the same sequence. */
function encode_message_entry(\Tauria\Schematools\Iterator $iter, \Tauria\Schematools\Flaterator $scope, string $name, $value, bool $variadic, ?string &$active_sequence): void
{
    $item = $scope->clone(false)->go_to($name);
    if ($item->tag_s() !== $name) { throw new InvalidArgumentException("Schema item {$name} was not found"); }
    $row = $item->get();
    $sequence = $row['sequence'] ?? false;
    if ($sequence && (! is_array($value) || ! array_is_list($value))) { throw new InvalidArgumentException("Sequence {$name} requires an indexed array"); }
    $values = $sequence ? $value : array($value);
    $has_wire_item = false;
    foreach ($values as $element) {
        if ($row['type'] === 'FLAG' && $element !== true && $element !== 1) { continue; }
        if (($row['type'] === 'FLOAT32' || $row['type'] === 'FLOAT64') && is_float($element) && is_nan($element)) { continue; }
        $has_wire_item = true;
    }
    if ($variadic && $sequence && $has_wire_item && $active_sequence === $name && ! $iter->write_tl(0)) {
        throw new RuntimeException('Unable to write sequence separator');
    }
    foreach ($values as $element) { encode_message_named($iter, $scope, $name, $element); }
    if ($has_wire_item) { $active_sequence = $sequence ? $name : null; }
}

function encode_message_named(\Tauria\Schematools\Iterator $iter, \Tauria\Schematools\Flaterator $scope, string $name, $value): void
{
    $item = $scope->clone(false)->go_to($name);
    if ($item->tag_s() !== $name) {
        throw new InvalidArgumentException("Schema item {$name} was not found");
    }
    $row = $item->get();
    if ($row['sub'] > 0) {
        if (! is_array($value)) {
            throw new InvalidArgumentException("Scope {$name} requires an array");
        }
        if (! $iter->write_scope($row['item'])) {
            throw new RuntimeException("Unable to open scope {$name}");
        }
        encode_message_scope($iter, $item, $value, $row['type'] === 'VARIADIC');
        if (! $iter->write_end()) {
            throw new RuntimeException("Unable to close scope {$name}");
        }
        encoder_continue_after_end($iter);
        return;
    }
    if (($row['type'] === 'FLOAT32' || $row['type'] === 'FLOAT64') && is_float($value) && is_nan($value)) {
        return;
    }
    if ($row['type'] === 'FLAG') {
        if ($value !== true && $value !== 1) {
            if ($iter->diagnose('FLAG_FALSE_OMITTED', ['row' => $row, 'original_value' => $value])) { throw new RuntimeException("Flag {$name} omission was vetoed"); }
            return;
        }
        if (! $iter->write_bool($row['item'], null)) {
            throw new RuntimeException("Unable to write flag {$name}");
        }
        return;
    }
    if (! $iter->write($row['item'], $value, $row['type'])) {
        throw new RuntimeException("Unable to write item {$name}");
    }
}

/** Keep a closed child TE when the parent still has more items to append. */
function encoder_continue_after_end(\Tauria\Schematools\Iterator $iter): void
{
    $reflection = new \ReflectionClass(\Tauria\Schematools\Iterator::class);
    $next = $reflection->getProperty('p_next');
    $next->setAccessible(true);
    $position = $next->getValue($iter);
    foreach (array('p_idx', 'p_val') as $name) {
        $property = $reflection->getProperty($name);
        $property->setAccessible(true);
        $property->setValue($iter, $position);
    }
    foreach (array('p_tag', 'p_lc', 'p_vlen') as $name) {
        $property = $reflection->getProperty($name);
        $property->setAccessible(true);
        $property->setValue($iter, 0);
    }
    $writable = $reflection->getProperty('p_writable');
    $writable->setAccessible(true);
    $writable->setValue($iter, true);
}
