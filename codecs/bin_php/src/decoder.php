<?php

require_once __DIR__ . '/Iterator.php';
require_once __DIR__ . '/Flaterator.php';

/** Decode a complete simple-TLV message into PHP values described by a flat schema. */
function decode_message(array &$schema, string &$message, bool $strict = false, ?callable $error_cb = null): array
{
    $flat = new \Tauria\Schematools\Flaterator($schema, $message, $error_cb, $strict);
    $flat->reset();
    return decode_message_scope($flat, true);
}

/** Group sequence occurrences within one binary scope. */
function decode_message_scope(\Tauria\Schematools\Flaterator $flat, bool $variadic): array
{
    $result = array();
    $active_name = null;
    while ($flat->next()->tag_s() !== '') {
        $row = $flat->get();
        if ($variadic && $flat->has_sequence_boundary()) { $active_name = null; }
        $value = decode_message_item($flat, $row);
        if (is_null($value)) {
            continue;
        }
        $name = $row['name'];
        $sequence = $row['sequence'] ?? false;
        if ($variadic && $sequence && $active_name === $name) {
            $last = array_key_last($result);
            $result[$last][$name][] = $value;
        } elseif ($variadic && $sequence) {
            $result[] = array($name => array($value));
        } elseif ($variadic && $row['type'] === 'FLAG') {
            $result[] = $name;
        } elseif ($variadic) {
            $result[] = array($name => $value);
        } elseif ($sequence) {
            if (! array_key_exists($name, $result)) { $result[$name] = array(); }
            $result[$name][] = $value;
        } else {
            $result[$name] = $value;
        }
        if ($variadic) { $active_name = $sequence ? $name : null; }
    }
    return $result;
}

/** @param array $row */
function decode_message_item(\Tauria\Schematools\Flaterator $flat, array $row)
{
    if ($row['sub'] > 0) {
        $child = $flat->clone();
        return decode_message_scope($child, $row['type'] === 'VARIADIC');
    }
    if ($row['type'] === 'FLAG') {
        return true;
    }
    $value = $flat->read();
    if (($row['type'] === 'FLOAT32' || $row['type'] === 'FLOAT64') && is_float($value) && is_nan($value)) {
        return null;
    }
    if ($value === null) {
        throw new RuntimeException("Unable to decode schema item {$row['name']}");
    }
    return $value;
}
