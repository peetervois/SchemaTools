<?php
/**
 * TauSchema Codec PHP
 *
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. Neither the name of author nor the names of
 *    contributors may be used to endorse or promote products derived from
 *    this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */
namespace Tauria\Schematools;

class Iterator
{

    /**
     * Initiate the iterator structure and use the message to parse.
     * The iterator works on pre-allocated binary memory blob - string in PHP.
     * The binary message can have at most of the number of bytes of the message.
     *
     * if $message is positive integer, then empty buffer will be allocated.
     * if $message is string, then the string is referenced.
     *
     * @param
     *            string | int $message - reference to buffer or integer
     */
    function __construct(&$message, ?callable $error_cb = null, bool $strict = false)
    {
        $this->p_error_cb = $error_cb ?? ($strict ? [self::class, 'strict_error_callback'] : [self::class, 'permissive_error_callback']);
        if (is_int($message) && ($message > 0)) {
            // start of empty buffer with length
            $msg = str_repeat(chr(0), $message);
            $msg[0] = chr(0);
            $this->p_msg = &$msg;
        } else if (is_string($message)) {
            // it is preallocated memory
            $this->p_msg = &$message;
        } else {
            // incorrect argument given
            $msg = "\0x07";
            $this->p_msg = &$msg;
        }
        $this->p_ebuf = strlen($this->p_msg);
    }

    static function permissive_error_callback(string $reason, array $details = []): bool
    {
        error_log('TschCodec: ' . $reason . (isset($details['message']) ? ': ' . $details['message'] : ''));
        return false;
    }

    static function strict_error_callback(string $reason, array $details = []): bool
    {
        self::permissive_error_callback($reason, $details);
        return in_array($reason, ['SCHEMA_CLAMP_MIN', 'SCHEMA_CLAMP_MAX', 'DESTINATION_CLAMP_MIN', 'DESTINATION_CLAMP_MAX', 'SOURCE_TYPE_WIDER', 'FLAG_FALSE_OMITTED', 'UNSAFE_WIRE_STRUCTURE', 'COLLECTION_TAG_CHECK', 'INVALID_TL_HINT'], true);
    }

    private function report(string $reason, array $details = []): bool
    {
        $callback = $this->p_error_cb;
        return (bool)$callback($reason, $details);
    }

    function diagnose(string $reason, array $details = []): bool { return $this->report($reason, $details); }

    private static function integer_bounds(string $format): ?array
    {
        if (!preg_match('/^(U|S)INT(8|16|32|64)$/', strtoupper($format), $match)) { return null; }
        $bits = (int)$match[2];
        if ($match[1] === 'U') {
            $max = $bits === 64 ? PHP_INT_MAX : (2 ** $bits) - 1;
            return [0, $max, false];
        }
        if ($bits === 64) { return [PHP_INT_MIN, PHP_INT_MAX, true]; }
        return [-(2 ** ($bits - 1)), (2 ** ($bits - 1)) - 1, true];
    }

    private function clamp_integer($value, string $format, bool &$veto)
    {
        $bounds = self::integer_bounds($format);
        if (is_null($bounds) || (!is_int($value) && !is_float($value)) || !is_finite((float)$value)) { return null; }
        $original = $value;
        $value = (int)$value;
        if ($value < $bounds[0]) { $value = $bounds[0]; $veto = $this->report('SCHEMA_CLAMP_MIN', ['type' => $format, 'original_value' => $original]); }
        else if ($value > $bounds[1]) { $value = $bounds[1]; $veto = $this->report('SCHEMA_CLAMP_MAX', ['type' => $format, 'original_value' => $original]); }
        else { }
        return $value;
    }

    /**
     * Reset the iterator to the beginning, keep ref to buffer.
     *
     * @return \tauschema\Iterator
     */
    function reset()
    {
        $this->p_idx = 0;
        $this->p_next = 0;
        $this->p_val = 0;
        $this->p_tag = - 1;
        $this->p_vlen = 0;
        $this->p_scope = 0;
        $this->p_lc = 0;
        $this->p_writable = true;

        return $this;
    }

    /** Enable TL-length jumps while skipping a collection. Use only for trusted or validated input. */
    function trust_tl()
    {
        $this->p_trust_tl = true;
        return $this;
    }

    /**
     * Return true if the characer is EOS (End of Scope) or EOF (End of File)
     *
     * @return boolean
     */
    function is_end()
    {
        return ($this->p_tag == 0) && ($this->p_lc == 0) && ($this->p_val == -1);
    }

    /**
     * Format the end of the buffer.
     */
    function format()
    {
        $this->p_msg[$this->p_next] = chr(0);
    }

    /**
     * Return true if iterator is ok; false if it is broken
     *
     * @return boolean
     */
    function is_ok()
    {
        $notok = false;
        $notok = $notok || ($this->p_ebuf == - 1); // there is no buffer pointed
        $notok = $notok || ($this->p_idx == - 1); // idx is pointing to nothing
        $notok = $notok || ($this->p_idx >= $this->p_ebuf); // index is out of buffer or end of buffer
        $notok = $notok || ($this->p_next == - 1); // next is pointing to nothing
        $notok = $notok || ($this->p_next > $this->p_ebuf); // next is pointing out of buffer
        $notok = $notok || (($this->p_next == $this->p_idx) && ($this->p_val != $this->p_next)); // iter->p_val has incorrect value
        return ! $notok;
    }

    /**
     * Check if the iterator is complete
     *
     * @return boolean - true if all the elements of TLV have been parsed
     */
    function is_complete()
    {
        // we do not check if iter is ok here, because that would reduce dimensions
        if ($this->p_val != $this->p_next) { return true; }
        // An empty TLV has no payload bytes, but its length field completes the item.
        return ($this->p_lc == 2) && ($this->p_vlen == 0) && ($this->p_tag >= 0) && (($this->p_next - $this->p_idx) > $this->vluint_len(($this->p_tag << 2) | 2));
    }

    /**
     * Return true if the value is null.
     *
     * @return boolean
     */
    function is_null()
    {
        return $this->p_val == - 1;
    }

    /**
     * Check if the iterator has not parsed TLV.
     *
     * @return boolean - true if the iterator is clean for write
     */
    function is_clean()
    {
        if (! $this->is_ok())
            return false;
        return ($this->p_next == $this->p_idx) && ($this->p_val == $this->p_next);
    }

    /**
     * Return if the iterator is at start of scope
     *
     * @return boolean
     */
    function is_scope()
    {
        return ($this->p_lc == 3) && ($this->p_tag >= 0);
    }

    /**
     * Return amount of free space in buffer
     *
     * @throws \Exception
     * @return number
     */
    function buff_free()
    {
        if ($this->p_ebuf <= 0)
            throw new \Exception("No buffer attached");
        $ti = $this->clone();
        while ((! $ti->is_end()) && ($ti->is_ok())) {
            $ti->exit_scope();
        }
        if ($ti->is_ok()) {
            return $this->p_ebuf - $ti->p_idx - 1;
        }
        return 0;
    }

    /**
     * Decode from binary buffer the variable length unsigned integer
     *
     * @return number
     */
    function decode_vluint()
    {
        $rv = 0;
        $x = 0;
        $s = 0;
        if ($this->p_next != $this->p_val)
            throw new \Exception("Incorrect moment to read vluint");
        do {
            if (! $this->is_ok()) {
                return - 1;
            }
            if ($this->p_next >= $this->p_ebuf) {
                $this->p_ebuf = - 1; // ran out of buffer
                return - 1;
            }
            $x = ord($this->p_msg[$this->p_next]);
            if (($s + 1) < 32) {
                // we do not support bigger numbers for vluint
                $rv |= ($x & 0x7f) << $s;
                $s += 7;
            }
            $this->p_next += 1;
        } while ((($x & 0x80) == 0x80) && ($s < 32));
        $this->p_val = $this->p_next;
        return $rv;
    }

    /**
     * Encode to binary buffer the variable length unsigned integer.
     *
     * @param integer $val
     *            - the value to encode
     * @return boolean - true on success.
     */
    function encode_vluint($val)
    {
        $x = $val;
        $b = 0;
        if ($this->is_complete())
            return false; // the iterator is complete already
        do {
            if (! $this->is_ok())
                return false;
            $b = ($x & (~ 0x7f)) ? 0x80 : 0x00;
            $b |= $x & 0x7f;
            $this->p_msg[$this->p_next] = chr($b);
            $this->p_next ++;
            $x >>= 7;
        } while ($x != 0);
        $this->p_val = $this->p_next;
        return true;
    }

    /**
     * Calculate memory length of the resulting vluint.
     *
     * @param number $val
     * @return number
     */
    function vluint_len($val)
    {
        $rv = 1;
        for ($i = 0x80; ($i <= $val) && ($i > 0); $i <<= 7) {
            $rv ++;
        }
        return $rv;
    }

    /**
     * Moves iterator to next element.
     * Decodes from binary buffer next TLV item
     * and stores info inside iter element.
     *
     * It skips nested collections and stops at TE.
     *
     * It stays onto the current scope and jumps over the subscope. Also it stays
     * into end of scope or end of file tag.
     *
     * When returning false, then there was end of scope or end of file or the
     * next element does not exist or the iterator becomes invalid.
     *
     * @return boolean - true on success, false on failure.
     */
    function next()
    {
        if (! $this->is_ok() || $this->is_end()) { return false; }
        $pos = $this->p_next;
        $depth = ($this->is_scope()) ? 1 : 0;
        while ($depth > 0) {
            $scan = $this->clone();
            $scan->p_idx = $pos;
            $scan->p_next = $pos;
            $scan->p_val = $pos;
            $raw = $scan->decode_vluint();
            if (($raw < 0) || ($raw == 0)) {
                if ($raw == 0) { $depth--; $pos = $scan->p_next; continue; }
                $this->p_ebuf = -1; return false;
            }
            $lc = $raw & 3;
            if ($lc == 3) { $depth++; }
            else if ($lc == 1) {
                $valueStart = $scan->p_next;
                do { if ($scan->p_next >= $scan->p_ebuf) { $this->p_ebuf = -1; return false; } } while ((ord($scan->p_msg[$scan->p_next++]) & 0x80) != 0);
                if (($raw === 1) && $this->p_trust_tl) {
                    $scan->p_lc = 1;
                    $scan->p_val = $valueStart;
                    $scan->p_vlen = $scan->p_next - $valueStart;
                    $len = $scan->decoded_uint();
                    if (is_null($len) || ($len < 0) || ($len > $scan->p_ebuf - $scan->p_next)) { $this->p_ebuf = -1; return false; }
                    $scan->p_next += $len;
                }
            } else if ($lc == 2) {
                $len = $scan->decode_vluint();
                if (($len < 0) || ($len > $scan->p_ebuf - $scan->p_next)) { $this->p_ebuf = -1; return false; }
                $scan->p_next += $len;
            }
            $pos = $scan->p_next;
        }
        if ($pos >= $this->p_ebuf) { $this->p_ebuf = -1; return false; }
        $this->p_idx = $pos;
        $this->p_next = $pos;
        $this->p_val = $pos;
        $raw = $this->decode_vluint();
        if ($raw < 0) { $this->p_ebuf = -1; return false; }
        if ($raw == 0) { $this->p_tag = 0; $this->p_lc = 0; $this->p_val = -1; $this->p_vlen = 0; $this->p_writable = true; return false; }
        $this->p_lc = $raw & 3;
        $this->p_tag = $raw >> 2;
        $this->p_vlen = 0;
        if ($this->p_lc == 1) {
            $this->p_val = $this->p_next;
            do { if ($this->p_next >= $this->p_ebuf) { $this->p_ebuf = -1; return false; } } while ((ord($this->p_msg[$this->p_next++]) & 0x80) != 0);
            $this->p_vlen = $this->p_next - $this->p_val;
        } else if ($this->p_lc == 2) {
            $len = $this->decode_vluint();
            if (($len < 0) || ($len > $this->p_ebuf - $this->p_next)) { $this->p_ebuf = -1; return false; }
            $this->p_vlen = $len;
            $this->p_val = $this->p_next;
            $this->p_next += $len;
        } else { $this->p_val = -1; }
        $this->p_writable = false;
        return true;
    }

    /** Return true when the current item is the TL block-length control. */
    function is_tl(): bool
    {
        return $this->is_ok() && ($this->p_tag === 0) && ($this->p_lc === 1) && ($this->p_val >= 0);
    }

    /** Read the current TL block length without changing iterator position. */
    function read_tl(?int &$length): bool
    {
        if (! $this->is_tl()) { return false; }
        $decoded = $this->decoded_uint();
        if (is_null($decoded) || ($decoded < 0)) { return false; }
        $length = $decoded;
        return true;
    }

    /** Validate that TL ends at a complete same-scope item boundary. */
    function validate_tl(): bool
    {
        $length = 0;
        if (! $this->read_tl($length) || ($length > $this->p_ebuf - $this->p_next)) { return false; }
        $target = $this->p_next + $length;
        $scan = $this->clone();
        $scan->p_trust_tl = false;
        $scan->p_idx = $this->p_next;
        $scan->p_next = $this->p_next;
        $scan->p_val = $this->p_next;
        $scan->p_tag = -1;
        $scan->p_vlen = 0;
        $scan->p_lc = 0;
        while ($scan->p_idx < $target) {
            $advanced = $scan->next();
            if ($scan->p_idx === $target) { break; }
            if ((! $advanced) || $scan->is_end()) { return false; }
            if (($scan->p_lc !== 3) && ($scan->p_next > $target)) { return false; }
        }
        return $scan->p_idx === $target;
    }

    /** Trust TL and position the iterator so next() starts at its destination. */
    function skip_tl(): bool
    {
        $length = 0;
        if (! $this->read_tl($length) || ($length > $this->p_ebuf - $this->p_next)) { return false; }
        $this->p_next += $length;
        return true;
    }

    /** Append a canonical TL control element. */
    function write_tl(int $length): bool
    {
        return ($length >= 0) && ($this->write(0, $length, 'UINT') > 0);
    }

    /** Encode a standalone canonical or exact-width TL control element. */
    static function encode_tl(int $length, ?int $width = null): ?string
    {
        if ($length < 0) { return null; }
        if (is_null($width)) {
            $width = 1;
            for ($value = $length; $value >= 0x80; $value >>= 7) { $width++; }
        }
        if (($width < 1) || (($width * 7 < PHP_INT_SIZE * 8 - 1) && ($length >= (1 << ($width * 7))))) { return null; }
        $value = $length;
        $encoded = "\x01";
        for ($index = 0; $index < $width; $index++) {
            $encoded .= chr(($value & 0x7f) | (($index + 1 < $width) ? 0x80 : 0));
            $value >>= 7;
        }
        return $value === 0 ? $encoded : null;
    }

    /** Patch an exact-width TL value in a binary string without resizing it. */
    static function patch_tl(string &$binary, int $value_offset, int $width, int $length): bool
    {
        $ok = ($value_offset >= 0) && ($width > 0) && ($length >= 0) && ($value_offset + $width <= strlen($binary));
        if ($ok && ($width * 7 < PHP_INT_SIZE * 8 - 1)) { $ok = $length < (1 << ($width * 7)); }
        for ($index = 0; $ok && ($index < $width); $index++) { $ok = ((ord($binary[$value_offset + $index]) & 0x80) !== 0) === ($index + 1 < $width); }
        if ($ok) {
            for ($index = 0; $index < $width; $index++) {
                $binary[$value_offset + $index] = chr(($length & 0x7f) | (($index + 1 < $width) ? 0x80 : 0));
                $length >>= 7;
            }
        }
        return $ok && ($length === 0);
    }

    /**
     * Enter the iterator into subscope if the iterator is at the beginning of scope.
     * Returns false if the entry into scope failed. Iterator stays to position.
     *
     * If the $tag parameter is default or 0, then the current position of iterator
     * has to be entered.
     *
     * @param number $tag
     *            - the next tag of the scope to enter
     * @return boolean
     */
    function enter_scope($tag = 0)
    {
        $rv = true;
        if ($tag > 0)
            $rv = $this->go_to_tag($tag);
        $rv = $rv && $this->is_scope();

        if ($rv) {
            $this->p_idx = $this->p_next;
            $this->p_val = $this->p_next;
            $this->p_lc = 0;
            $this->p_scope += 1;
        }

        return $rv;
    }

    /**
     * Exit the iterator from current scope.
     * It does advance the iterator to the
     * next element after end marker of the current scope. But it does not decode
     * the next element. Uset the ->next() after this.
     *
     * If it returns false, then the iterator is mostlikely not usable anymore.
     *
     * @return boolean
     */
    function exit_scope()
    {
        $rv = $this->is_ok();

        while ($rv && (! $this->is_end())) {
            $rv = $this->next();
        }
        if (! $this->is_ok()) {
            $rv = false;
        } else if ($this->p_scope == 0) {
            // A root iterator may finish at the message TE.
            $rv = true;
        } else if ($this->is_end()) {
            // advance the iterator
            $this->p_idx = $this->p_next;
            $this->p_val = $this->p_next;
            $this->p_lc = 0;
            $this->p_scope -= 1;
            $rv = true;
        } else {
            $rv = false;
        }
        return $rv;
    }

    /**
     * Advance the iterator to the next tag in the scope.
     *
     * @param number $tag
     * @return boolean
     */
    function go_to_tag($tag)
    {
        while ($this->next()) {
            // echo " tag is " . $this->tag() . "\n";
            if ($this->tag() == $tag) {
                // the tag has been found
                return true;
            }
        }
        return false;
    }

    /**
     * Open new scope on the binary stream.
     * Scopes are COLLECTION or VARIADIC
     *
     * The iterator will enter into the scope
     *
     * @param int $tag
     * @return boolean
     */
    function write_scope(int $tag)
    {
        if (! $this->is_ok())
            throw new \Exception("The iterator is not ok");
        if ($this->is_complete() && $this->p_writable && ! $this->is_end()) {
            // Writing is append-only; the next TE is at the current end.
            $this->p_idx = $this->p_next;
            $this->p_val = $this->p_next;
            $this->p_tag = 0;
            $this->p_lc = 0;
        }
        if ($this->is_complete() && ! $this->is_end())
            throw new \Exception("scope can only be appended");
        if ($this->p_scope == - 1)
            throw new \Exception("no more scopes can be added");
        $k = $tag;
        $k <<= 2;
        $k += 3;
        $at_end = $this->is_end();

        if ($at_end) {
            // prepare for adding to the end of the file, clean the iter
            $this->p_next = $this->p_idx;
            $this->p_val = $this->p_idx;
            $this->p_lc = 0;
            $this->p_tag = 0;
        }

        if (! $this->encode_vluint($k) || ($this->p_next >= $this->p_ebuf)) {
            $this->p_next = $this->p_idx;
            if ($at_end && ($this->p_next < $this->p_ebuf))
                $this->format();
            return false;
        }
        // The child iterator starts immediately after TC.  Keep the current
        // scope writable; the zero TE marker is supplied when the scope is
        // closed rather than reserving it before the first child.
        $this->p_idx = $this->p_next;
        $this->p_val = $this->p_next;
        $this->p_lc = 3;
        $this->p_scope += 1;
        $this->p_tag = $tag;
        $this->p_writable = true;
        return true;
    }

    /**
     * Close lastly open scope
     *
     * @return boolean
     */
    function write_end()
    {
        if (! $this->is_ok())
            throw new \Exception("The iterator is not ok");
        if ($this->is_complete() && $this->p_writable && ! $this->is_end()) {
            $this->p_idx = $this->p_next;
            $this->p_val = $this->p_next;
            $this->p_tag = 0;
            $this->p_lc = 0;
        }
        if ($this->is_complete() && ! $this->is_end())
            throw new \Exception("End of scope can only be appended");
        if ($this->p_scope <= 0)
            throw new \Exception("Can not close root scope");
        // TE is the single zero byte in simple-TLV.  The old PHP codec
        // emitted the obsolete LC=3/tag=0 form (0x03).
        $k = 0;
        $at_end = $this->is_end();

        if ($at_end) {
            // prepare for adding to the end of the file, clean the iter
            $this->p_next = $this->p_idx;
            $this->p_val = $this->p_idx;
            $this->p_lc = 0;
            $this->p_tag = 0;
        }

        if (! $this->encode_vluint($k) || ($this->p_next >= $this->p_ebuf)) {
            $this->p_next = $this->p_idx;
            if ($at_end && ($this->p_next < $this->p_ebuf))
                $this->format();
            return false;
        }
        if ($at_end && ($this->p_next < $this->p_ebuf))
            $this->format();
        $this->p_val = - 1;
        $this->p_lc = 0;
        $this->p_scope -= 1;
        $this->p_tag = 0;
        $this->p_val = -1;
        return true;
    }

    /**
     * Read the iterator value field as BOOL
     *
     * @param
     *            reference boolean $value - resulting value
     * @return boolean - true if read was successful, false - if unsuccessful
     */
    function read_bool(bool &$value)
    {
        if (! $this->is_ok())
            throw new \Exception("The iterator is not ok");
        if (! $this->is_complete())
            return false;
        if ($this->p_vlen == 0) {
            $value = true;
            return true;
        } else
            for ($i = 0; $i < $this->p_vlen; $i ++) {
                if (ord($this->p_msg[$this->p_val + $i]) != 0) {
                    $value = true;
                    return true;
                }
            }
        $value = false;
        return true;
    }

    /**
     * Write the iterator value field as BOOL.
     * When the value is NULL then the value is considered true and it is stored
     * in the field in shortest possible way (tag only). Otherwise as uint8_t
     * or the entire existing field is filled with value.
     *
     * @param int $tag
     * @param boolean $value
     * @return boolean
     */
    function write_bool(int $tag, $value = NULL)
    {
        if (is_null($value)) { return $this->write($tag, NULL, "NULL") > 0; }
        if (! is_bool($value)) { throw new \Exception("Argument must be of type NULL or bool."); }
        return $this->write($tag, $value ? 1 : 0, "UINT") > 0;
    }

    /** Decode the compact simple-TLV integer payload without changing state. */
    private function decoded_uint()
    {
        if (($this->p_lc != 1) || ($this->p_val < 0)) { return NULL; }
        $value = 0;
        $shift = 0;
        for ($i = 0; $i < $this->p_vlen; $i++) {
            $byte = ord($this->p_msg[$this->p_val + $i]);
            if (($shift >= 64) || (($shift == 63) && (($byte & 0x7e) != 0))) { return NULL; }
            $value |= (($byte & 0x7f) << $shift);
            $shift += 7;
        }
        return $value;
    }

    /** Decode the signed two's-complement base-128 simple-TLV payload. */
    private function decoded_sint()
    {
        if (($this->p_lc != 1) || ($this->p_val < 0) || ($this->p_vlen == 0)) { return NULL; }
        $value = 0;
        $shift = 0;
        $byte = 0;
        for ($i = 0; $i < $this->p_vlen; $i++) {
            $byte = ord($this->p_msg[$this->p_val + $i]);
            if ($shift > 63) { return NULL; }
            $payload = $byte & 0x7f;
            if ($shift == 63) {
                if (($payload != 0) && ($payload != 0x7f)) { return NULL; }
                $value |= (($payload & 1) << 63);
            } else { $value |= ($payload << $shift); }
            $shift += 7;
        }
        if (($shift < 64) && (($byte & 0x40) != 0)) { $value |= (-1 << $shift); }
        return $value;
    }

    /**
     * Read the iterator value field as any variable
     *
     * format codes:
     * BOOL
     * SINT UINT FLOAT32 FLOAT64
     * UTF8 BLOB
     *
     * @param any $value
     *            - the reference to output variable (number or string)
     * @param string $format
     *            - the format code of the pack
     * @return number - value bytes read, or positive success for a zero-length BLOB; 0 on failure
     */
    function read(&$value, string $format)
    {
        if (! $this->is_ok())
            throw new \Exception("The iterator is not ok");
        $bounds = self::integer_bounds($format);
        $base_format = is_null($bounds) ? $format : ($bounds[2] ? 'SINT' : 'UINT');
        switch ($base_format) {
            // PHP's pack/unpack formats are selected explicitly below.
            case "BOOL":
                {
                    return $this->read_bool($value) ? 1 : 0;
                    break;
                }
            case "UINT":
                $decoded = $this->decoded_uint();
                if (is_null($decoded)) { return 0; }
                if (!is_null($bounds)) { $veto = false; $decoded = $this->clamp_integer($decoded, $format, $veto); $value = $decoded; if ($veto) { return 0; } }
                $value = $decoded;
                return $this->p_vlen;
            case "SINT":
                $decoded = $this->decoded_sint();
                if (is_null($decoded)) { return 0; }
                if (!is_null($bounds)) { $veto = false; $decoded = $this->clamp_integer($decoded, $format, $veto); $value = $decoded; if ($veto) { return 0; } }
                $value = $decoded;
                return $this->p_vlen;
            case "FLOAT32":
            case "FLOAT64":
                if (($this->p_lc != 2) || (($this->p_vlen != 4) && ($this->p_vlen != 8))) { return 0; }
                $value = ($this->p_vlen == 4) ? unpack("g", $this->p_msg, $this->p_val)[1] : unpack("e", $this->p_msg, $this->p_val)[1];
                if (is_infinite($value)) { $value = $value < 0 ? ($this->p_vlen == 4 ? -3.4028234663852886e38 : -PHP_FLOAT_MAX) : ($this->p_vlen == 4 ? 3.4028234663852886e38 : PHP_FLOAT_MAX); }
                return $this->p_vlen;
            case "UTF8":
                {
                    if ($this->p_vlen <= 0)
                        return 0;
                    
                    $value = substr($this->p_msg, $this->p_val, $this->p_vlen);
                    if($value[0] == "\x00"){
                       $value = "";
                    }
                    else{
                       $value = trim($value);
                    }
                    break;
                }
            case "BLOB":
                {
                    if (($this->p_lc != 2) || ! $this->is_complete()) { return 0; }
                    $value = substr($this->p_msg, $this->p_val, $this->p_vlen);
                    if ($this->p_vlen == 0) { return 1; }
                    break;
                }
            default:
                return 0;
        }
        return $this->p_vlen;
    }

    /**
     * Write to the location of iterator any finite value.
     * When the iter already
     * contains an element, it does verify it the tags match and the lengths match.
     * When value is NULL, and format is ZERO a null item will be written.
     * Numeric values use the generic PHP integer or float representation.
     * When value is integer and format is BLOB or UTF8, then integer length of
     * the zeroed blob is written.
     *
     * format codes:
     * BOOL
     * SINT UINT FLOAT32 FLOAT64
     * UTF8 BLOB
     * NULL - append a tag-only field.
     *
     * @param int $tag
     *            - the tag of the data item
     * @param unknown $value
     *            - the value field
     * @param string $format
     *            - format identifier
     * @return number|unknown
     */
    function write(int $tag, $value = NULL, string $format = "NULL")
    {
        if (! $this->is_ok())
            throw new \Exception("The iterator is not ok");
        $bounds = self::integer_bounds($format);
        $wire_format = is_null($bounds) ? $format : ($bounds[2] ? 'SINT' : 'UINT');
        if (!is_null($bounds) && !is_null($value)) {
            $veto = false;
            $value = $this->clamp_integer($value, $format, $veto);
            if (is_null($value) || $veto) { return 0; }
        }
        if ($wire_format == "BOOL") {
            return $this->write_bool($tag, $value);
        }
        if ($this->is_complete() && $this->p_writable) { $this->next(); }
        $at_end = $this->is_end();
        $cpy = $this->clone();
        $finalize = function (int $rv) use ($at_end, $cpy) {
            if (! $rv) {
                $this->copy_from($cpy);
            }
            if ($rv && $at_end && ($this->p_next < $this->p_ebuf)) {
                $this->format();
            }
            return $rv;
        };
        $write_val = function ($value, string $format) {
            $str = '';
            switch ($format) {
                case "UINT":
                    if (! is_int($value) || ($value < 0)) { return $str; }
                    do { $byte = $value & 0x7f; $value = intdiv($value, 128); if ($value > 0) { $byte |= 0x80; } $str .= chr($byte); } while ($value > 0);
                    break;
                case "SINT":
                    if (! is_int($value)) { return $str; }
                    do { $byte = $value & 0x7f; $value = $value >> 7; $more = !(($value == 0 && (($byte & 0x40) == 0)) || ($value == -1 && (($byte & 0x40) != 0))); if ($more) { $byte |= 0x80; } $str .= chr($byte); } while ($more);
                    break;
                case "FLOAT32":
                case "FLOAT64":
                    if (! is_float($value) && ! is_int($value)) { return $str; }
                    if (is_nan((float)$value)) { return $str; }
                    $limit = $format === "FLOAT32" ? 3.4028234663852886e38 : PHP_FLOAT_MAX;
                    if (is_infinite((float)$value)) { $value = $value < 0 ? -$limit : $limit; }
                    else if ($value > $limit) { $value = $limit; }
                    else if ($value < -$limit) { $value = -$limit; }
                    else { }
                    $str = pack($format === "FLOAT32" ? "g" : "e", (float)$value);
                    break;
                case "UTF8":
                case "BLOB":
                    if (is_int($value))
                        $str = str_repeat(chr(0), $value);
                    else if (is_string($value))
                        $str = &$value;
                    else
                        return $str;
                default:
                    return $str;
            }
            return $str;
        };

        if ($at_end) {
            // prepare for adding to the end of the file, clean the iter
            $this->p_next = $this->p_idx;
            $this->p_val = $this->p_idx;
            $this->p_lc = 0;
            $this->p_tag = 0;
        }

        if ($this->is_complete() && ! $this->is_end()) {
            // Simple-TLV messages are append-only.  A decoded item is never
            // rewritten in place; callers construct a separate response.
            return $finalize(0);
        }
        if (! $this->is_clean()) {
            return $finalize(0); // if the iter is not clean we can not write
        } else {
            // we are appending to the stream
            $this->p_tag = $tag;
            $tag <<= 2;
            $str = '';
            if (! is_null($value))
            $str = $write_val($value, $wire_format);
            $len = strlen($str);
            $empty_blob = ($wire_format == "BLOB") && (($value === '') || ($value === 0));
            if (($len > 0) || $empty_blob) {
                $tag += (($wire_format == "UINT") || ($wire_format == "SINT")) ? 1 : 2;
            }
            $this->p_lc = $tag & 3;
            $headerLength = $this->vluint_len($tag);
            if (($tag & 3) == 2) { $headerLength += $this->vluint_len($len); }
            if (($headerLength + $len) >= ($this->p_ebuf - $this->p_next)) { return $finalize(0); }
            // write the tag
            if (! $this->encode_vluint($tag))
                return $finalize(0);
            if ($len == 0) {
                if ($empty_blob) {
                    if (! $this->encode_vluint(0)) { return $finalize(0); }
                    $this->p_vlen = 0;
                    $this->p_writable = true;
                    return $finalize(1);
                }
                // null value was requested
                $this->p_val = - 1;
                $this->p_vlen = 0;
                $this->p_writable = true;
                return $finalize(1);
            }
            // TLV carries a length; TV carries its self-delimiting VLUINT
            // directly after the tag.
            if (($tag & 3) == 2) {
                if (! $this->encode_vluint($len)) { return $finalize(0); }
            } else {
                $this->p_val = $this->p_next;
            }
            // write the value
            if ((($this->p_next + $len) <= $this->p_next) || (($this->p_next + $len) > $this->p_ebuf))
                return $finalize(0); // overflow
            if (! is_null($value)) {
                for ($i = 0; $i < $len; $i ++)
                    $this->p_msg[$this->p_val + $i] = $str[$i];
            } else {
                for ($i = 0; $i < $len; $i ++)
                    $this->p_msg[$this->p_val + $i] = chr(0);
            }
            $this->p_next += $len;
            $this->p_vlen = $len;
            $this->p_writable = true;
            return $finalize($len);
        }
    }

    function tag()
    {
        if (! $this->is_ok())
            throw new \Exception("The iterator is not ok");
        return $this->p_tag;
    }

    function vlen()
    {
        if (! $this->is_ok())
            throw new \Exception("The iterator is not ok");
        if ($this->p_val == - 1)
            return 0;
        if ($this->is_complete())
            return $this->p_vlen;
        return 0;
    }

    function &message()
    {
        return $this->p_msg;
    }

    function idx()
    {
        return $this->p_idx;
    }

    /* ========================================================================== */

    /**
     * Pointer to the buffer end, if p_ebuf == -1, then the iter is invalid.
     */
    private int $p_ebuf = - 1;

    /**
     * The message string to compose or to parse.
     */
    private string $p_msg = '';

    /**
     * Index to start of element of current iterator.
     */
    private int $p_idx = 0;

    /**
     * Index to position of next item.
     */
    private int $p_next = 0;

    /**
     * Index to the value field or -1,
     *
     * if val == next, then the iter is incomplete,
     * if val == next, then the iter is incomplete,
     * if val == next, then the iter is incomplete,
     * if val == -1, then the value is null.
     */
    private int $p_val = 0;

    /**
     * Tag value of the item.
     */
    private int $p_tag = - 1;

    /**
     * Length of the value part.
     */
    private int $p_vlen = 0;

    /**
     * The scope depth of the structure.
     */
    private int $p_scope = 0;

    /**
     * The l and c bits of the tag,
     *
     * if lc == 4 then
     * the iterator points to end of buffer.
     */
    private int $p_lc = 0;

    /** Opt in to TL-length jumps only when advancing past collection contents. */
    private bool $p_trust_tl = false;

    private bool $p_writable = true;

    private $p_error_cb;

    /**
     * Return current message decoded as HEX strings 
     *
     */
    function debug_msg()
    {
        $clone = $this->clone();
        $clone->reset();
        $message = $this->p_msg;
        $message_length = strlen($message);
        
        $message = bin2hex($message);
        $message = chunk_split($message, 2, ' ');
        
        $indexes = range(0, $message_length - 1); 
        $scopes = [];
        $tags = [];
        
        $last_scope = $clone->p_tag;
        
        $clone->next();
        while( !$clone->is_end() ){
            if($clone->p_tag){
                
                if($clone->is_scope() ){    
                    $clone->enter_scope();
                    
                    $tags[] = $clone->p_tag;
                    $scopes[] = " {";
                    
                    $last_scope = substr(str_repeat(" ", 2).$clone->p_tag, - 2);
                }
                else{
                    $tags[] = $clone->p_tag;
                    $scopes[] = "__";
                    
                    $len = $clone->vlen();
                    $tags[] = "__";
                    $scopes[] = "__";
                    while($len){
                        $tags[] = "__";
                        $scopes[] = "__";
                        $len--;
                    }
                    
                }
            }

            else if($clone->is_end()){
                $clone->exit_scope();
                $tags[] = $last_scope; 
                $scopes[] = ' }';
            }
            else{
                
            }
            $clone->next();
        }
        
        foreach($indexes as &$index)
        {
            $index = substr(str_repeat("0", 2).$index, - 2);
        }
        foreach($tags as &$tag)
        {
            $tag = substr(str_repeat(" ", 2).$tag, - 2);
        }
        
        $indexes = implode(' ', $indexes);
        $scopes = implode(' ', $scopes); 
        $tags = implode(' ', $tags);
       
        
        $rv = "";
        $rv .= substr(str_repeat(' ', 10)."MSG: ", - 10) . $message . "\n";
        //$rv .= substr(str_repeat(' ', 10)."INDX: ", - 10) . $indexes . "\n";
        $rv .= substr(str_repeat(' ', 10)."SCOPES: ", - 10) . $scopes . "\n";
        $rv .= substr(str_repeat(' ', 10)."TAGS: ", - 10) . $tags . "\n";
        
        return $rv;
    }
    
    /**
     * Copy the values of other iterator to this.
     *
     * @param unknown $iter
     */
    function copy_from($iter)
    {
        $this->p_ebuf = $iter->p_ebuf;
        $this->p_msg = &$iter->p_msg;
        $this->p_idx = $iter->p_idx;
        $this->p_next = $iter->p_next;
        $this->p_val = $iter->p_val;
        $this->p_tag = $iter->p_tag;
        $this->p_vlen = $iter->p_vlen;
        $this->p_scope = $iter->p_scope;
        $this->p_lc = $iter->p_lc;
        $this->p_trust_tl = $iter->p_trust_tl;
        $this->p_writable = $iter->p_writable;
        $this->p_error_cb = $iter->p_error_cb;
    }

    /**
     * Clone properly this object
     *
     * @return \tauschema\Iterator
     */
    function clone()
    {
        $tmpbuf = 2;
        $rv = new Iterator($tmpbuf);
        $rv->copy_from($this);
        return $rv;
    }
}

?>
