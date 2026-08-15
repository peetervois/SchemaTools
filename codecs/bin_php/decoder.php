<?php

require_once __DIR__ . '/src/Iterator.php';
require_once __DIR__ . '/src/Flaterator.php';

/**
 * Decode a complete simple-TLV message into PHP values described by a flat schema.
 *
 * The anonymous root message is returned as an ordered PHP list. Collection members
 * are associative entries; variadic members are ordered entries, with primitive
 * values wrapped as one-entry associative arrays and flags represented by names.
 *
 * @param array $schema generated flat-tree schema
 * @param string $message binary simple-TLV message
 * @return array
 */
function decode_message(array &$schema, string &$message): array
{
    $flat = new \Tauria\Schematools\Flaterator($schema, $message);
    $result = array();
    $flat->reset();
    while ($flat->next()->tag_s() !== '') {
        $row = $flat->get();
        $value = decode_message_item($flat, $row);
        $result[] = array($row['name'] => $value);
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
    if ($value === null) {
        throw new RuntimeException("Unable to decode schema item {$row['name']}");
    }
    return $value;
}
