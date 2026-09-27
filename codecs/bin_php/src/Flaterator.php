<?php
/**
 * TauSchema Check PHP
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

use Tauria\Schematools\Iterator;

class Flaterator
{

    /**
     * Initiate the flat tree iterator and message iterator.
     *
     * @param
     *            string | int $message - reference to buffer or integer
     * @param array $schema
     */
    function __construct(Array &$schema, &$message = Null, ?callable $error_cb = null, bool $strict = false)
    {
        foreach ($schema as $row) {
            $type = strtoupper((string)($row['type'] ?? ''));
            if (((int)($row['item'] ?? -1) === 0) && (($type === 'FLAG') || ($type === 'BOOL') || preg_match('/^(U|S)INT(8|16|32|64)$/', $type))) {
                throw new \InvalidArgumentException('Schema item 0 collides with TE or TL wire control');
            }
        }
        $this->p_schema = $schema;
        $this->p_error_cb = $error_cb ?? ($strict ? [Iterator::class, 'strict_error_callback'] : [Iterator::class, 'permissive_error_callback']);
        $this->p_error_state = (object)['has_errors' => false];
        $this->p_iter = new Iterator($message, $this->p_error_cb, $strict);
        $this->reset();
    }

    private function report(string $reason, array $details = [], bool $probe = false): bool
    {
        $callback = $this->p_error_cb;
        $veto = (bool)$callback($reason, $details);
        if (!$probe || $veto) { $this->p_error_state->has_errors = true; }
        return $veto;
    }

    function has_errors(): bool { return $this->p_error_state->has_errors; }

    function reset_errors(): self { $this->p_error_state->has_errors = false; return $this; }

    /**
     * Reset the flaterator to beginning
     *
     * @return \tauschema\Flaterator
     */
    function reset()
    {
        $this->p_idx = - 1;
        $this->p_scope = 0;
        $this->p_iter->reset();
        $this->p_seen_tags = [];
        $this->p_sequence_boundary = false;
        return $this;
    }

    /** Enable trusted TL-length jumps in the binary iterator, if present. Call before cloning scopes. */
    function trust_tl(): self
    {
        if ($this->p_iter !== null) { $this->p_iter->trust_tl(); }
        return $this;
    }

    /**
     * Iterate in flat tree to the ID in the subscope.
     * The first subscope is the root scope. In case it stops on collection
     * or variadic, it will enter into that scope on the beginning of the next
     * call of go_to.
     *
     * The argument can be relational from current position:
     * "name1.name2.name3"
     * or
     * [ 1, "name2", "name3 ]
     * or just a integer
     * 1
     * or just a string
     * "name1"
     *
     * if id is integer then it is searched as tag item
     *
     * if id is string then it is searched as item name
     *
     * if id is array then elements are treated as path to the item.
     *
     * @param
     *            int | string | array $id
     * @return \tauschema\Flaterator - this object
     */
    function go_to($id)
    {
        if ($this->p_idx == 0) {
            // the iterator is stuck
            return $this;
        }

        if (is_string($id)) {
            // check if the string is relational
            // like name1.name2.name3
            $arr = explode(".", $id);
            if (count($arr) > 1) {
                return $this->go_to($arr);
            }
        } else if (is_array($id)) {
            // the argument is relational array
            // like [ 1, "name2", "name3" ]
            for ($i = 0; ($i < count($id)) && ($this->p_idx != 0); $i ++) {
                $this->go_to($id[$i]);
            }
            return $this;
        }
        // from this on, the id is either simple string or number

        if (($this->p_idx > 0) && $this->is_tag($id) && ((is_null($this->p_iter)) || ((! $this->p_iter->is_end()) && ($this->p_iter->tag() == $this->p_schema[$this->p_idx]["item"])))) {
            return $this;
        }

        if (($this->p_idx > 0) && ($this->p_schema[$this->p_idx]["sub"] > 0) && (($this->p_scope != $this->p_idx) || ((! is_null($this->p_iter)) && $this->p_iter->is_scope()))) {
            // the iterator has been stopping on the scope
            // in this case we advance the scope pointer
            $this->p_scope = $this->p_idx;
            // $this->p_idx = $this->p_schema[$this->p_idx]["sub"];
            if ((! is_null($this->p_iter)) && (! $this->p_iter->enter_scope())) {
                $this->p_idx = 0; // dead end
                return $this;
            }
        }

        // start from the beginning of the scope
        $this->p_idx = $this->p_schema[$this->p_scope]["sub"];

        $comp = function ($itm) {
            if (is_int($itm)) {
                return ($this->p_schema[$this->p_idx]["item"] == $itm);
            } else if (is_string($itm)) {
                return ($this->p_schema[$this->p_idx]["name"] == $itm);
            }
            return false;
        };

        while ($this->p_idx > 0) {
            if ($comp($id)) {
                // the item was found from schema, find it from the binary too
                if ((is_null($this->p_iter)) || ((! $this->p_iter->is_end()) && ($this->p_iter->tag() == $this->p_schema[$this->p_idx]["item"])) || $this->wire_go_to_tag($this->p_schema[$this->p_idx]["item"])) {
                    break;
                }
                $this->p_idx = 0;
            } else {
                $this->p_idx = $this->p_schema[$this->p_idx]["next"];
            }
        }

        return $this;
    }

    private function wire_go_to_tag(int $tag): bool
    {
        $this->p_sequence_boundary = false;
        while ($this->p_iter->next()) {
            if ($this->p_iter->is_tl()) {
                $this->p_sequence_boundary = true;
                if (! $this->p_iter->validate_tl()) { $this->report('INVALID_TL_HINT', ['message' => 'TL does not end at a same-scope item boundary']); }
                continue;
            }
            if ($this->p_iter->tag() === $tag) { return true; }
        }
        return false;
    }

    /**
     * Advance the iterator to next element on message.
     *
     * @return \tauschema\Flaterator
     */
    function next()
    {
        $this->p_sequence_boundary = false;
        if (is_null($this->p_iter)) {
            // we do not have binary iterator, only flat tree iteration
            if ($this->p_idx == - 1) {
                // we have initiated iterator
                $this->p_idx = $this->p_schema[$this->p_scope]["sub"];
            }
            if ($this->p_idx > 0) {
                $this->p_idx = $this->get()["next"];
            }
        } else {
            do {
                if (! $this->p_iter->next()) { $this->p_idx = 0; return $this; }
                if ($this->p_iter->is_tl()) {
                    $this->p_sequence_boundary = true;
                    if (! $this->p_iter->validate_tl()) { $this->report('INVALID_TL_HINT', ['message' => 'TL does not end at a same-scope item boundary']); }
                    continue;
                }
                $this->p_idx = $this->p_schema[$this->p_scope]["sub"];
                while (($this->p_idx > 0) && ($this->p_iter->tag() != $this->get()["item"])) { $this->p_idx = $this->get()["next"]; }
                if ($this->p_idx == 0) { $this->p_sequence_boundary = true; $this->report('SCHEMA_UNKNOWN_ITEM', ['tag' => $this->p_iter->tag()]); continue; }
                $collection = ($this->p_schema[$this->p_scope]['type'] ?? '') === 'COLLECTION';
                $tag = $this->p_iter->tag();
                if ($collection && !($this->get()['sequence'] ?? false) && isset($this->p_seen_tags[$tag]) && $this->report('COLLECTION_TAG_CHECK', ['tag' => $tag, 'row' => $this->get()], true)) { $this->p_idx = 0; continue; }
                $this->p_seen_tags[$tag] = true;
                break;
            } while (true);
        }
        return $this;
    }

    function has_sequence_boundary(): bool { return $this->p_sequence_boundary; }

    /**
     * Advance the iterator to the EOF
     *
     * @return \tauschema\Flaterator
     */
    function go_eof()
    {
        $this->reset();
        if (! is_null($this->p_iter)) {
            $this->p_iter->exit_scope();
            if (! $this->p_iter->is_end()) {
                $this->reset();
                throw new \Exception("Advancing to EOF failed.");
            }
        }
        return $this;
    }

    /**
     * Get the flat tree row.
     * The is associative array with elements
     * "item"=>tlvid, "name"=>"jsonname", "type"=>"TYPENAME",
     * "desc"=>"long description"
     *
     * @return Array
     */
    function get()
    {
        return $this->p_schema[$this->p_idx];
    }

    /**
     * Clone the Flaterator.
     * If the index is on scope, then change the current
     * scope to the indexed item on the cloned flaterator
     *
     * @param boolean $enter
     *            - false if do not enter into scope
     * @return \tauschema\Flaterator
     */
    function clone($enter = true)
    {
        $message = Null;
        $rv = new Flaterator($this->p_schema, $message, $this->p_error_cb);
        $rv->p_idx = $this->p_idx;
        $rv->p_scope = $this->p_scope;
        $rv->p_error_state = $this->p_error_state;
        $rv->p_seen_tags = $this->p_seen_tags;
        $rv->p_sequence_boundary = $this->p_sequence_boundary;
        $rv->p_iter = is_null($this->p_iter) ? Null : $this->p_iter->clone();
        if ($enter && ($rv->p_idx > 0) && ($rv->p_schema[$rv->p_idx]["sub"] > 0) && ($this->p_scope != $this->p_idx)) {
            // the iterator has been stopping on the scope
            // in this case we advance the scope pointer
            $rv->p_scope = $rv->p_idx;
            $rv->p_seen_tags = [];
            // $this->p_idx = $this->p_schema[$this->p_idx]["sub"];
            if ((! is_null($this->p_iter)) && (! $rv->p_iter->enter_scope())) {
                $rv->p_idx = 0; // dead end
            }
        }
        return $rv;
    }

    /**
     * Get the tag of current item in string format
     *
     * @return string
     */
    function tag_s()
    {
        if ($this->p_idx > 0) {
            return $this->p_schema[$this->p_idx]["name"];
        }
        return "";
    }
    
    /**
     * Check if the parameter matches with tag or name of current item in schema
     * 
     * @param unknown $itm
     * @return boolean
     */
    function is_tag( $itm )
    {
        if (is_int($itm)) {
            return ($this->p_schema[$this->p_idx]["item"] == $itm);
        } else if (is_string($itm)) {
            return ($this->p_schema[$this->p_idx]["name"] == $itm);
        }
        return false;
    }

    /**
     * Read the value based of current item. It does not change furrent flaterator
     * and does create a copy before it does advance to the id field.
     *
     * Note that the scope items will return true and end of scope false.
     * Blob and utf8 will return PHP strings.
     * It does return Null when the iterator is not correctly set.
     *
     * @param mixed $id
     * @return mixed value of the item.
     */
    function read($id = Null)
    {
        $rv = 0;

        if (is_null($this->p_iter))
            throw new \Exception("Can not call read without binary iterator");

        $fl = $this->clone();

        if (! is_null($id)) {
            // the index has been provided, use goto
            $fl->go_to($id);
        }

        if ($fl->p_idx == 0) {
            // finding the item has failed, nothing to read
            return Null;
        }

        // now we are in position
        if ($fl->p_iter->read($rv, $fl->get()["type"]) <= 0) {
            return Null;
        }

        return $rv;
    }

    /**
     * Write value into current item or add into the end of the message.
     * 
     * In case of mismatch with the schema, it will trhow exception.
     *
     * @param $value -
     *            the value or array to write
     * @param $id -
     *            the item name for writing
     * @return boolean true if the writing was successful
     */
    function write($value, $id = Null)
    {
        if (is_null($this->p_iter)) {
            throw new \Exception("Can not call write without binary iterator");
        }
        $rv = true;
        $fl = $this->clone();

        if (is_string($id)) {
            // check if the string is relational
            // like name1.name2.name3
            $id = explode(".", $id); // even if only one element is added    
        }

        if (is_array($id)) {
            // the argument is relational array
            // like [ "name1", "name2", "name3" ]
            for ($i = count($id) - 1; $i >= 0; $i --) {
                $value = Array(
                    "{$id[$i]}" => $value
                );
            }
        }

        {
            // Only successful option is to append to the message.
            // The value is turned into array in any case
            $fl->go_eof();
            // produce only flat tree iterator
            $it = $fl->clone();
            $it->p_iter = Null;
            // recursion write primitives from array, returns false on failure
            // throws exception on misuse or incorrect data structure
            $primitives = function ($a, $fl, $it) use (&$primitives) {
                $rv = true;
                if (is_string($a) || is_integer($a)) {
                    
                    // a tagonly boolean = True is requested to be written
                    $mit = $it->clone()->go_to($a);
                    if (! $mit->is_tag($a)) {
                        throw new \Exception(" the key {$a} is not in schema");
                    }
                    if ($mit->get()["type"] != "BOOL") {
                        throw new \Exception(" the key {$a} is not BOOL in schema");
                    }
                    $rv = $rv && $fl->p_iter->write($mit->get()["item"], Null, "BOOL");
                    // done
                } else if (is_array($a)) {   
                    if (! (array_values($a)!==$a)) {
                        // it is a case with variadic, we need list for its values
                        // plain list can be removed, we simply recurse through it
                        for ($i = 0; $rv && ($i < count($a)); $i ++) {
                            $rv = $primitives($a[$i], $fl, $it);
                        }
                        // done
                    } else {
                        $k = array_keys($a); // array of the keys
                        for ($i = 0; $rv && ($i < count($a)); $i ++) {
                            if (! is_string($k[$i])) {
                                // this is case of single tag boolean
                                $rv = $rv && $primitives($a[$k[$i]], $fl, $it);
                                continue;
                            }
                            // check the scope of the key
                            $mit = $it->clone()->go_to($k[$i]);
                            if (! $mit->is_tag($k[$i])) {
                                throw new \Exception(" the key {$k[$i]} is not in schema");
                            }
                            // the item has been found
                            if (is_array($a[$k[$i]])) {
                                // the item shall be object of a kind
                                if ($mit->get()["sub"] == 0) {
                                    throw nex\Exception("{$k[$i]} is not a scope in schema");
                                }
                                // it is also a scope
                                $rv = $rv && $fl->p_iter->write_scope($mit->get()["item"]);
                                $rv = $rv && $primitives($a[$k[$i]], $fl, $mit);
                                $rv = $rv && $fl->p_iter->write_end();
                            } else {
                                // the item is not a scope
                                if ($mit->get()["sub"] > 0) {
                                    throw nex\Exception("{$k[$i]} is not a primitive in schema");
                                }
                                $rv = $rv && $fl->p_iter->write($mit->get()["item"], $a[$k[$i]], $mit->get()["type"]);
                            }
                        }
                        // done
                    }
                }
                return $rv;
            };

            $rv = $primitives($value, $fl, $it);
        }

        return $rv;
    }

    /**
     * The reference to the flat tree.
     *
     * @var array
     */
    private $p_schema = Array(
        Array(
            "sub" => 0,
            "item" => 0,
            "name" => "",
            "desc" => "",
            "type" => ""
        )
    );

    /**
     * The iterator's current index to flat tree .
     *
     * If the idx is 0 then the element has not been found, -1 if reset.
     *
     * @var integer
     */
    private int $p_idx = - 1;

    /**
     * The iterator's index to scope opener.
     * 0 is always root scope opener.
     *
     * @var integer
     */
    private int $p_scope = 0;

    /**
     * Reference to the message iterator object.
     *
     * @var Iterator
     */
    private ?Iterator $p_iter = Null;

    private $p_error_cb;

    private object $p_error_state;

    private array $p_seen_tags = [];

    private bool $p_sequence_boundary = false;
    
    /**
     * Return current message decoded as HEX strings
     *
     */
    function debug_msg()
    {
        //$clone = $this->p_iter->clone();
        //$clone->reset();
        
        $this->reset();
        
        $clone = $this->p_iter->clone();
        
        $message = $this->p_iter->message();
        $message_length = strlen($message);
        
        $message = bin2hex($message);
        $message = chunk_split($message, 2, ' ');
        
        $indexes = range(0, $message_length - 1);
        $scopes = [];
        $tags = [];
        
        $formated = "\nTLV:\n[\n";
        
        $formatted_indent = [];
        $formatted_indent[] = "  ";
        
        $scope_idx = [];
        $scope_idx[] = $this->p_schema[0]["sub"];
        
        $last_scope = [];
        $last_scope[] = "";  
        
        
        $clone->next();
        while( !$clone->is_end() )
        {
            echo $clone->tag() . " " . $clone->vlen() . "\n";
            if($clone->is_end()){
                
                $clone->exit_scope();
                $tags[] = $last_scope[count($last_scope) - 1];
                $scopes[] = ' }';
                
                array_pop($formatted_indent);
                $formated .= implode('', $formatted_indent)."},\n";
                
                array_pop($scope_idx);
                array_pop($last_scope);
            }
            else if( $clone->is_ok() )
            {
                $tag = $clone->tag();
                $name = "";
                
                if($clone->is_scope() )
                {
                    $tags[] = $tag;
                    $scopes[] = " {";
                    
                    $last_scope[] = substr(str_repeat(" ", 2).$tag, - 2);
                    
                    $idx = $scope_idx[count($scope_idx) - 1];
                    while($idx)
                    {
                        $current_scope = $this->p_schema[$idx];
                        if($current_scope["item"] == $tag)
                        {
                            break;
                        }
                        $idx = $current_scope["next"];
                    }
                    
                    $name = $current_scope["name"];
                    $scope_idx[] = $current_scope["sub"];
                    $type = $current_scope["type"];
                    
                    $formated .= implode('', $formatted_indent)."$name:  \t// TAG: $tag TYPE: $type\n" . implode('', $formatted_indent) . "{\n";
                    $formatted_indent[] = "    ";
                    
                    $clone->enter_scope();
                }
                else{
                    $tags[] = $tag;
                    $scopes[] = "__";
                    
                    $len = $clone->vlen() + 1;
                    
                    while($len){
                        $tags[] = "__";
                        $scopes[] = "__";
                        $len--;
                    }
                    
                    $idx = $scope_idx[count($scope_idx) - 1];
                    while($idx)
                    {
                        $current_scope = $this->p_schema[$idx];
                        if($current_scope["item"] == $tag)
                        {
                            break;
                        }
                        $idx = $current_scope["next"];
                    }
                    $name = $current_scope["name"];
                    $len = $clone->vlen();
                    $type = $current_scope["type"];
                    
                    $value = "";
                    $clone->read($value, $type);
                    $formated .= implode('', $formatted_indent)."$name:\t $value,  \t// TAG: $tag LENGTH: $len TYPE: $type\n";
                }
            }
            else{
                
            }
            $clone->next();
        }
        
        $formated .= "];\n";
        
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
        
        $rv .= $formated;
        
        return $rv;
    }
}

?>
