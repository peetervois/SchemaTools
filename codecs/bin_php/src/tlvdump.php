<?php

require_once __DIR__ . '/Iterator.php';

/**
 * Format a complete simple-TLV message as a readable, indented dump.
 *
 * The schema is the generated flat-tree array used by Flaterator.  The
 * binary message is kept as a string and is never modified.  Unknown binary
 * items are shown as unknown(tag=...), which makes this helper useful when
 * inspecting forward-compatible messages as well as valid schema data.
 * 
03                                 'info' COLLECTION {                      // Description of the device information...
  058c01                             'msglen' UINT32 = 140                  // maximal supported length of message...
  0a06646576696365                   'name' UTF8 = "device"                 // Device name.
  23                                 'slice' COLLECTION {                   // slice request of UTF8 items...
    0900                               'orig' UINT32 = 0                    // The origin of the blob...
    0603616263                         'data' BLOB = 0x616263               // {exp} The data slice returned.
  00                                 }
  27                                 'schbin' VARIADIC {                    // list of schema rows...
    07                                 'schrow' COLLECTION {                // The binary schema row...
      1d01                               'idx' UINT16 = 1                   // {req}{exp} Index of the row
      0a04696e666f                       'name' UTF8 = "info"               // Item name in the code and json.
    00                                 }
  00                                 }
00                                 }
 *
 * @param array $schema generated flat schema rows
 * @param string $message complete simple-TLV message
 * @return string multiline dump
 */
function tlv_dump(array &$schema, string &$message): string
{
    $iter = new \Tauria\Schematools\Iterator($message);
    $iter->reset();
    $lines = array("TLV:", tlv_dump_line('', '', '['));
    tlv_dump_scope($iter, $schema, 0, 0, $lines, true);
    $lines[] = tlv_dump_line('', '', ']');
    return implode("\n", $lines) . "\n";
}

/** @param array<int, array<string, mixed>> $schema */
function tlv_dump_scope(\Tauria\Schematools\Iterator $iter, array &$schema, int $scope, int $depth, array &$lines, bool $root = false): void
{
    $index = ($scope > 0) ? $schema[$scope]['sub'] : $schema[0]['sub'];

    while ($iter->next()) {
        if ($iter->is_tl()) {
            $length = 0;
            $read = $iter->read_tl($length);
            $valid = $read && $iter->validate_tl();
            $lines[] = tlv_dump_line(str_repeat('  ', $depth), tlv_dump_encoded_item($iter), $read ? ('TL = ' . $length . ($valid ? '' : ' <invalid>')) : 'TL <invalid>');
            continue;
        }
        $tag = $iter->tag();
        $rowIndex = tlv_dump_find_index($schema, $index, $tag);
        $row = ($rowIndex > 0) ? $schema[$rowIndex] : null;
        $indent = str_repeat('  ', $depth);
        $encoded = ($row !== null && ((int)$row['sub'] > 0)) ? tlv_dump_tag_bytes($iter) : tlv_dump_encoded_item($iter);
        if ($row === null) {
            $lines[] = tlv_dump_line($indent, $encoded, 'unknown(tag=' . $tag . ')');
            continue;
        }

        $name = (string)$row['name'];
        $type = (string)$row['type'];
        if ((int)$row['sub'] > 0) {
            $lines[] = tlv_dump_line($indent, $encoded, "'" . $name . "' " . $type . ' {', $row['desc']);
            $child = $iter->clone();
            if ($child->enter_scope()) {
                tlv_dump_scope($child, $schema, $rowIndex, $depth + 1, $lines);
            } else {
                $lines[] = tlv_dump_line(str_repeat('  ', $depth + 1), '', '<invalid scope>');
            }
            continue;
        }

        $value = tlv_dump_value($iter, $type);
        $lines[] = tlv_dump_line($indent, $encoded, "'" . $name . "' " . $type . ' = ' . $value, $row['desc']);
    }
    if (!$root) {
        $lines[] = tlv_dump_line(str_repeat('  ', $depth), '00', '}');
    }
}

/** Format one row with aligned hexadecimal and description columns. */
function tlv_dump_line(string $indent, string $encoded, string $label, string $description = ''): string
{
    if (strlen($encoded) > 32) {
        $encoded = substr($encoded, 0, 29) . '...';
    }
    $description = trim((string)$description);
    $description = preg_replace('/\\s+/', ' ', $description);
    if ($description === null) { $description = ''; }
    if (strlen($description) > 40) {
        $description = substr($description, 0, 37) . '...';
    }
    $left = $indent . str_pad($encoded, 32);
    $right = $label;
    $line = $left . ' ' . $right;
    if ($description !== '') {
        $line = str_pad($line, 80) . ' // ' . $description;
    }
    return $line;
}

/** Return only the encoded tag (TC header) of the current item. */
function tlv_dump_tag_bytes(\Tauria\Schematools\Iterator $iter): string
{
    $message = $iter->message();
    $start = $iter->idx();
    $end = $start;
    $length = strlen($message);
    do {
        if ($end >= $length) { return ''; }
        $byte = ord($message[$end]);
        $end++;
    } while (($byte & 0x80) !== 0);
    return bin2hex(substr($message, $start, $end - $start));
}

/** Return the exact encoded bytes belonging to the current item. */
function tlv_dump_encoded_item(\Tauria\Schematools\Iterator $iter): string
{
    $scan = $iter->clone();
    $start = $iter->idx();
    $message = $scan->message();
    $scan->next();
    $end = $scan->idx();
    if ($end <= $start) {
        $end = strlen($message);
    }
    return bin2hex(substr($message, $start, $end - $start));
}

/** Find a schema row index in one flat-tree scope by binary tag. */
function tlv_dump_find_index(array &$schema, int $index, int $tag): int
{
    while ($index > 0) {
        if ((int)$schema[$index]['item'] === $tag) {
            return $index;
        }
        $index = (int)$schema[$index]['next'];
    }
    return 0;
}

/** Convert a decoded item to a compact, unambiguous display value. */
function tlv_dump_value(\Tauria\Schematools\Iterator $iter, string $type): string
{
    if ($type === 'FLAG') {
        return 'true';
    }
    $value = false;
    if ($type === 'BOOL') {
        return $iter->read_bool($value) ? ($value ? 'true' : 'false') : '<invalid>';
    }
    if ($iter->read($value, $type) <= 0) {
        return '<invalid>';
    }
    if ($type === 'BLOB') {
        return '0x' . bin2hex($value);
    }
    if ($type === 'UTF8') {
        return json_encode($value, JSON_UNESCAPED_UNICODE | JSON_UNESCAPED_SLASHES);
    }
    if (is_float($value)) {
        return (string)$value;
    }
    return var_export($value, true);
}

?>
