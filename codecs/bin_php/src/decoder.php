<?php

require_once __DIR__ . '/Iterator.php';
require_once __DIR__ . '/Flaterator.php';

/** Decode a complete simple-TLV message into PHP values described by a flat schema. */
function decode_message(array &$schema, string &$message, bool $strict = false, ?callable $error_cb = null): array
{
    $flat = new \Tauria\Schematools\Flaterator($schema, $message, $error_cb, $strict);
    $result = array();
    $flat->reset();
    while ($flat->next()->tag_s() !== '') {
        $row = $flat->get();
        $value = decode_message_item($flat, $row);
        if (is_null($value)) {
            continue;
        }
        if ($row['type'] === 'FLAG') {
            $result[] = $row['name'];
        } else {
            $result[] = array($row['name'] => $value);
        }
    }
    return $result;
}

/** @param array $row */
function decode_message_item(\Tauria\Schematools\Flaterator $flat, array $row)
{
    if ($row['sub'] > 0) {
        $child = $flat->clone();
        $value = array();
        while ($child->next()->tag_s() !== '') {
            $childRow = $child->get();
            $childValue = decode_message_item($child, $childRow);
            if (is_null($childValue)) {
                continue;
            }
            if ($row['type'] === 'VARIADIC') {
                if ($childRow['type'] === 'FLAG') {
                    $value[] = $childRow['name'];
                } else {
                    $value[] = array($childRow['name'] => $childValue);
                }
            } else {
                $value[$childRow['name']] = $childValue;
            }
        }
        return $value;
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
