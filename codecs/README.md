# Binary TLV Format

The binary message format is as follows:

```
MESSAGE := TLV [,TLV [, ... ] ] [,TE]

TLV := VLUTAG [,VLUBLOB] [,VLULENGTH [,VALUE]]
TE := VLUTAG(0)

VLUTAG := VLUINT( TXLC )
VLUBLOB := VLUINT( VALUE )
VLULENTH := VLUINT( LENGTH )
VALUE := BYTE [,BYTE [,...] ]

TXLC := {TAG[31:2],L[1],C[1]}
VLUINT( X ) := {N[7]=(X>2^7-1),X[6:0]}[, {N[7]=(X>2^(2*7)-1,X[13:7]}[, ..] ]
```

Message contains sequence of TLV elements. Each TLV element must contain Tag value TXLC, 
where X is the tag of object, L flag defines if the VLULENGTH item follows. When the 
LENGTH is nonzero, then the value bytes follow as much as the length specifies. The flag
C indicates wether the tag is collection.

## Collections, values

The VLUTAG bits T[1:0] named as LC in the TXLC define what will follow.

| X>0  | LC  | Alias  | Description  |
| ---  | --- | ---    | ---  |
|  X   |  0  | TF     | The TLV item does contain VLUTAG only and is considered as primitive FLAG.  |
|  X   |  1  | TV     | The TLV item does contain VLUBLOB considered as value field. UINT, SINT, BOOL shall be encoded with this.  |
|  X   |  2  | TL     | The TLV item does contain VLULENGTH and when the encoded LENGTH > 0 then also VALUE of LENGTH bytes.  |
|  X   |  3  | TC     | The TLV item is compound of TLV items, is COLLECTION or VARIADIC.  |
|  0   |  0  | TE     | The TLV item does contain VLUTAG only, is EOC (end of collection or variadic).  |
|  X   |  ?  | TX     | or TXLC, Any TAG without specifying its meaning in specification but not TE. When it is TC then everything until its TE   |
|  0   |  3  | TD     | Collection instance of the device info, see below.  |

When message contains TE without opening TC, then this must be handled as end of message, since every message is anonymous VARIADIC.
It is advised that all collections are closed in message since it is proof of other party having succeeded of producing the full message.

The following table lists which primitives shall use which tags.

| Primitive   | Tag alias  |
| ---         | ---        |
| FLAG        | TF         |
| BOOL        | TV         |
| UINT        | TV         |
| SINT        | TV         |
| FLOAT       | TL         |
| UTF8        | TL         |
| BLOB        | TL         |
| COLLECTION  | TC ... TE  |
| VARIADIC    | TC ... TE  |
| MESSAGE     | ... [TE]   |



## Schema and Device info TLV

To use the binary messages, Schema needs to be known for all parties. The schema may be transferred and information about the device can be transferred with the special Schema interface. The device info messaging collection is opened with tag TD (0x03) and closed with tag TE (0x00)

The schema is verified by having all contextual item numbers and corresponding types matching together.
Both, the server and client may have compatible flat trees with differing indexes but with the same item numbers and types.

```
#
# Schema for exchange of the device information and interface Schema.
# This is the standardized way of this schema based binary device information
# Some fields are required in request {req}.
# Some fields are expected in response {exp}.
# Other fields shall be handled as optionals, then default is used.
#
 
slice : COLLECTION # generic slice
  #
  # Slice collection is used for transferring a piece of large data.
  #
  orig : UINT = 2  # The origin of the blob from the full data, 
                   #   count as 0 if omitted.
  size : UINT = 3  # {req} {exp} Max number of bytes in requested
                   #   elements. On response it is returned as 
                   #   total number of bytes in the field.
  data : BLOB = 1  # {exp} The data slice returned.
  #
slice : END
 
 
schrow : COLLECTION # Schema row
  #
  # The schema row in request and response.
  # The server is asked for item or idx
  # When the client knows about interested items, it may look for info based on
  # following keys
  #    idx - reading all indexes of flat tree
  #    item - looking for item from root scope, also (sub=0, item)
  #    sub, item - looking for item from subscope of collection or variadic
  # When slices are omitted in request, they are not responded
  #
  item : UINT = 1   # {req}{exp} Item number in the binary.
  idx  : UINT = 7   # {req}{exp} Index of the row
  name : slice = 2  # UTF8, Item name in the code and json.
  desc : slice = 3  # UTF8, Description of the item for engineer to read.
  type : UINT = 4   # {exp} Type number of the item.
  sub  : UINT = 5   # {exp} Flat tree index to first subitem 
                    #   of this item (COLLECTION and VARIADIC).
  next : UINT = 6   # {exp} Flat tree index to next item at the same scope.
schrow : END
 
 
info : COLLECTION = 0  # Description of the device information.
  #
  # Client asks for the device information and provides its own information.
  #
  # Server does respond to the request. 
  # Contains only requested items if exist. 
  # When the item does not exist, then the server will not
  # include it in response.
  #
  msglen  : UINT = 1      # {req} {exp} maximal supported length of message.
                          #   use 0 if unlimited or streaming is supported.
                          #   server shall use the most restrictive value from 
                          #   or from its own capability.
  name    : slice = 2     # UTF8, Device name.
  version : slice = 3     # UTF8, Device version.
  serial  : slice = 4     # UTF8, Device serial code.
  vendor  : slice = 5     # UTF8, Device vendor information.
  schtxt  : slice = 6     # UTF8, The schema as text file.
  schurl  : slice = 7     # UTF8, Link to the schema URL for retrieving it from the internet.
  schbin  : schrow = 8    # The binary item of schema flat tree.
info : END
 
```

## LICENSE



Copyright (C) 2020 by Tauria Ltd tauria@tauria.ee

Permission to use, copy, modify, and/or distribute this software for any purpose with or without fee is hereby granted.

THE SOFTWARE IS PROVIDED “AS IS” AND THE AUTHOR DISCLAIMS ALL WARRANTIES WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.