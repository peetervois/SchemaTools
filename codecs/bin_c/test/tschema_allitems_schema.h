
/* produced with command:
 $ ../../../schemacheck.py --C no-desc ../../../test/allitems.schema --out-path ./
*/

#ifndef _TSCHEMA_ALLITEMS_H_
#define _TSCHEMA_ALLITEMS_H_

#include "tschema_iterator.h"

   extern const tsch_blob_t tschema_allitems_flatrows;

   extern const tsch_size_t tschema_allitems_maxtag;

 #define TSCH_NAM_ALLITEMS_                                (0)
 #define TSCH_NAM_ALLITEMS__test_flag                      (383)
 #define TSCH_NAM_ALLITEMS__test_bool                      (332)
 #define TSCH_NAM_ALLITEMS__test_uint                      (483)
 #define TSCH_NAM_ALLITEMS__test_sint                      (438)
 #define TSCH_NAM_ALLITEMS__test_float32                   (393)
 #define TSCH_NAM_ALLITEMS__test_utf8                      (528)
 #define TSCH_NAM_ALLITEMS__test_blob                      (322)
 #define TSCH_NAM_ALLITEMS__test_float64                   (406)
 #define TSCH_NAM_ALLITEMS__test_uint16                    (493)
 #define TSCH_NAM_ALLITEMS__test_uint32                    (505)
 #define TSCH_NAM_ALLITEMS__test_uint8                     (517)
 #define TSCH_NAM_ALLITEMS__test_sint16                    (448)
 #define TSCH_NAM_ALLITEMS__test_sint32                    (460)
 #define TSCH_NAM_ALLITEMS__test_sint8                     (472)
 #define TSCH_NAM_ALLITEMS__test_root_sequence             (419)
 #define TSCH_NAM_ALLITEMS__test_collection                (342)
 #define TSCH_NAM_ALLITEMS__test_collection_a_flag         (29)
 #define TSCH_NAM_ALLITEMS__test_collection_a_bool         (8)
 #define TSCH_NAM_ALLITEMS__test_collection_a_uint         (108)
 #define TSCH_NAM_ALLITEMS__test_collection_a_sint         (75)
 #define TSCH_NAM_ALLITEMS__test_collection_a_float32      (44)
 #define TSCH_NAM_ALLITEMS__test_collection_a_float64      (54)
 #define TSCH_NAM_ALLITEMS__test_collection_a_utf8         (141)
 #define TSCH_NAM_ALLITEMS__test_collection_a_blob         (1)
 #define TSCH_NAM_ALLITEMS__test_collection_a_uint16       (115)
 #define TSCH_NAM_ALLITEMS__test_collection_a_uint32       (124)
 #define TSCH_NAM_ALLITEMS__test_collection_a_uint8        (133)
 #define TSCH_NAM_ALLITEMS__test_collection_a_sint16       (82)
 #define TSCH_NAM_ALLITEMS__test_collection_a_sint32       (91)
 #define TSCH_NAM_ALLITEMS__test_collection_a_sint8        (100)
 #define TSCH_NAM_ALLITEMS__test_collection_a_sequence     (64)
 #define TSCH_NAM_ALLITEMS__test_collection_a_flags        (36)
 #define TSCH_NAM_ALLITEMS__test_collection_sequence       (358)
 #define TSCH_NAM_ALLITEMS__seq_flag                       (181)
 #define TSCH_NAM_ALLITEMS__seq_bool                       (157)
 #define TSCH_NAM_ALLITEMS__seq_uint8                      (290)
 #define TSCH_NAM_ALLITEMS__seq_uint16                     (257)
 #define TSCH_NAM_ALLITEMS__seq_uint32                     (268)
 #define TSCH_NAM_ALLITEMS__seq_uint64                     (279)
 #define TSCH_NAM_ALLITEMS__seq_sint8                      (247)
 #define TSCH_NAM_ALLITEMS__seq_sint16                     (214)
 #define TSCH_NAM_ALLITEMS__seq_sint32                     (225)
 #define TSCH_NAM_ALLITEMS__seq_sint64                     (236)
 #define TSCH_NAM_ALLITEMS__seq_float32                    (190)
 #define TSCH_NAM_ALLITEMS__seq_float64                    (202)
 #define TSCH_NAM_ALLITEMS__seq_utf8                       (300)
 #define TSCH_NAM_ALLITEMS__seq_blob                       (148)
 #define TSCH_NAM_ALLITEMS__seq_collection                 (166)
 #define TSCH_NAM_ALLITEMS__seq_collection_value           (552)
 #define TSCH_NAM_ALLITEMS__seq_variadic                   (309)
 #define TSCH_NAM_ALLITEMS__seq_variadic_value             (552)
 #define TSCH_NAM_ALLITEMS__test_variadic                  (538)
 #define TSCH_NAM_ALLITEMS__test_variadic_a_flag           (29)
 #define TSCH_NAM_ALLITEMS__test_variadic_a_bool           (8)
 #define TSCH_NAM_ALLITEMS__test_variadic_a_uint           (108)
 #define TSCH_NAM_ALLITEMS__test_variadic_a_sint           (75)
 #define TSCH_NAM_ALLITEMS__test_variadic_a_float32        (44)
 #define TSCH_NAM_ALLITEMS__test_variadic_a_float64        (54)
 #define TSCH_NAM_ALLITEMS__test_variadic_a_utf8           (141)
 #define TSCH_NAM_ALLITEMS__test_variadic_a_blob           (1)
 #define TSCH_NAM_ALLITEMS__test_variadic_a_uint16         (115)
 #define TSCH_NAM_ALLITEMS__test_variadic_a_uint32         (124)
 #define TSCH_NAM_ALLITEMS__test_variadic_a_uint8          (133)
 #define TSCH_NAM_ALLITEMS__test_variadic_a_sint16         (82)
 #define TSCH_NAM_ALLITEMS__test_variadic_a_sint32         (91)
 #define TSCH_NAM_ALLITEMS__test_variadic_a_sint8          (100)
 #define TSCH_NAM_ALLITEMS__test_variadic_a_sequence       (64)
 #define TSCH_NAM_ALLITEMS__test_variadic_a_flags          (36)
 #define TSCH_NAM_ALLITEMS__test_variadic_a_collections    (15)

 #define TSCH_DSC_ALLITEMS_                                (0)
 #define TSCH_DSC_ALLITEMS__test_flag                      (0)
 #define TSCH_DSC_ALLITEMS__test_bool                      (0)
 #define TSCH_DSC_ALLITEMS__test_uint                      (0)
 #define TSCH_DSC_ALLITEMS__test_sint                      (0)
 #define TSCH_DSC_ALLITEMS__test_float32                   (0)
 #define TSCH_DSC_ALLITEMS__test_utf8                      (0)
 #define TSCH_DSC_ALLITEMS__test_blob                      (0)
 #define TSCH_DSC_ALLITEMS__test_float64                   (0)
 #define TSCH_DSC_ALLITEMS__test_uint16                    (0)
 #define TSCH_DSC_ALLITEMS__test_uint32                    (0)
 #define TSCH_DSC_ALLITEMS__test_uint8                     (0)
 #define TSCH_DSC_ALLITEMS__test_sint16                    (0)
 #define TSCH_DSC_ALLITEMS__test_sint32                    (0)
 #define TSCH_DSC_ALLITEMS__test_sint8                     (0)
 #define TSCH_DSC_ALLITEMS__test_root_sequence             (0)
 #define TSCH_DSC_ALLITEMS__test_collection                (0)
 #define TSCH_DSC_ALLITEMS__test_collection_a_flag         (0)
 #define TSCH_DSC_ALLITEMS__test_collection_a_bool         (0)
 #define TSCH_DSC_ALLITEMS__test_collection_a_uint         (0)
 #define TSCH_DSC_ALLITEMS__test_collection_a_sint         (0)
 #define TSCH_DSC_ALLITEMS__test_collection_a_float32      (0)
 #define TSCH_DSC_ALLITEMS__test_collection_a_float64      (0)
 #define TSCH_DSC_ALLITEMS__test_collection_a_utf8         (0)
 #define TSCH_DSC_ALLITEMS__test_collection_a_blob         (0)
 #define TSCH_DSC_ALLITEMS__test_collection_a_uint16       (0)
 #define TSCH_DSC_ALLITEMS__test_collection_a_uint32       (0)
 #define TSCH_DSC_ALLITEMS__test_collection_a_uint8        (0)
 #define TSCH_DSC_ALLITEMS__test_collection_a_sint16       (0)
 #define TSCH_DSC_ALLITEMS__test_collection_a_sint32       (0)
 #define TSCH_DSC_ALLITEMS__test_collection_a_sint8        (0)
 #define TSCH_DSC_ALLITEMS__test_collection_a_sequence     (0)
 #define TSCH_DSC_ALLITEMS__test_collection_a_flags        (0)
 #define TSCH_DSC_ALLITEMS__test_collection_sequence       (0)
 #define TSCH_DSC_ALLITEMS__seq_flag                       (0)
 #define TSCH_DSC_ALLITEMS__seq_bool                       (0)
 #define TSCH_DSC_ALLITEMS__seq_uint8                      (0)
 #define TSCH_DSC_ALLITEMS__seq_uint16                     (0)
 #define TSCH_DSC_ALLITEMS__seq_uint32                     (0)
 #define TSCH_DSC_ALLITEMS__seq_uint64                     (0)
 #define TSCH_DSC_ALLITEMS__seq_sint8                      (0)
 #define TSCH_DSC_ALLITEMS__seq_sint16                     (0)
 #define TSCH_DSC_ALLITEMS__seq_sint32                     (0)
 #define TSCH_DSC_ALLITEMS__seq_sint64                     (0)
 #define TSCH_DSC_ALLITEMS__seq_float32                    (0)
 #define TSCH_DSC_ALLITEMS__seq_float64                    (0)
 #define TSCH_DSC_ALLITEMS__seq_utf8                       (0)
 #define TSCH_DSC_ALLITEMS__seq_blob                       (0)
 #define TSCH_DSC_ALLITEMS__seq_collection                 (0)
 #define TSCH_DSC_ALLITEMS__seq_collection_value           (0)
 #define TSCH_DSC_ALLITEMS__seq_variadic                   (0)
 #define TSCH_DSC_ALLITEMS__seq_variadic_value             (0)
 #define TSCH_DSC_ALLITEMS__test_variadic                  (0)
 #define TSCH_DSC_ALLITEMS__test_variadic_a_flag           (0)
 #define TSCH_DSC_ALLITEMS__test_variadic_a_bool           (0)
 #define TSCH_DSC_ALLITEMS__test_variadic_a_uint           (0)
 #define TSCH_DSC_ALLITEMS__test_variadic_a_sint           (0)
 #define TSCH_DSC_ALLITEMS__test_variadic_a_float32        (0)
 #define TSCH_DSC_ALLITEMS__test_variadic_a_float64        (0)
 #define TSCH_DSC_ALLITEMS__test_variadic_a_utf8           (0)
 #define TSCH_DSC_ALLITEMS__test_variadic_a_blob           (0)
 #define TSCH_DSC_ALLITEMS__test_variadic_a_uint16         (0)
 #define TSCH_DSC_ALLITEMS__test_variadic_a_uint32         (0)
 #define TSCH_DSC_ALLITEMS__test_variadic_a_uint8          (0)
 #define TSCH_DSC_ALLITEMS__test_variadic_a_sint16         (0)
 #define TSCH_DSC_ALLITEMS__test_variadic_a_sint32         (0)
 #define TSCH_DSC_ALLITEMS__test_variadic_a_sint8          (0)
 #define TSCH_DSC_ALLITEMS__test_variadic_a_sequence       (0)
 #define TSCH_DSC_ALLITEMS__test_variadic_a_flags          (0)
 #define TSCH_DSC_ALLITEMS__test_variadic_a_collections    (0)

 #define TSCH_TAG_ALLITEMS_                                (0)         // 00
 #define TSCH_TAG_ALLITEMS__test_flag                      (1000)      // a01f
 #define TSCH_TAG_ALLITEMS__test_bool                      (1001)      // a51f
 #define TSCH_TAG_ALLITEMS__test_uint                      (1002)      // a91f
 #define TSCH_TAG_ALLITEMS__test_sint                      (1003)      // ad1f
 #define TSCH_TAG_ALLITEMS__test_float32                   (1004)      // b21f
 #define TSCH_TAG_ALLITEMS__test_utf8                      (1005)      // b61f
 #define TSCH_TAG_ALLITEMS__test_blob                      (1006)      // ba1f
 #define TSCH_TAG_ALLITEMS__test_float64                   (1007)      // be1f
 #define TSCH_TAG_ALLITEMS__test_uint16                    (1008)      // c11f
 #define TSCH_TAG_ALLITEMS__test_uint32                    (1009)      // c51f
 #define TSCH_TAG_ALLITEMS__test_uint8                     (1010)      // c91f
 #define TSCH_TAG_ALLITEMS__test_sint16                    (1011)      // cd1f
 #define TSCH_TAG_ALLITEMS__test_sint32                    (1012)      // d11f
 #define TSCH_TAG_ALLITEMS__test_sint8                     (1013)      // d51f
 #define TSCH_TAG_ALLITEMS__test_root_sequence             (1014)      // d91f
 #define TSCH_TAG_ALLITEMS__test_collection                (10)        // 2b
 #define TSCH_TAG_ALLITEMS__test_collection_a_flag         (1000)      // a01f
 #define TSCH_TAG_ALLITEMS__test_collection_a_bool         (1001)      // a51f
 #define TSCH_TAG_ALLITEMS__test_collection_a_uint         (1002)      // a91f
 #define TSCH_TAG_ALLITEMS__test_collection_a_sint         (1003)      // ad1f
 #define TSCH_TAG_ALLITEMS__test_collection_a_float32      (1004)      // b21f
 #define TSCH_TAG_ALLITEMS__test_collection_a_float64      (1007)      // be1f
 #define TSCH_TAG_ALLITEMS__test_collection_a_utf8         (1005)      // b61f
 #define TSCH_TAG_ALLITEMS__test_collection_a_blob         (1006)      // ba1f
 #define TSCH_TAG_ALLITEMS__test_collection_a_uint16       (1008)      // c11f
 #define TSCH_TAG_ALLITEMS__test_collection_a_uint32       (1009)      // c51f
 #define TSCH_TAG_ALLITEMS__test_collection_a_uint8        (1010)      // c91f
 #define TSCH_TAG_ALLITEMS__test_collection_a_sint16       (1011)      // cd1f
 #define TSCH_TAG_ALLITEMS__test_collection_a_sint32       (1012)      // d11f
 #define TSCH_TAG_ALLITEMS__test_collection_a_sint8        (1013)      // d51f
 #define TSCH_TAG_ALLITEMS__test_collection_a_sequence     (20)        // 51
 #define TSCH_TAG_ALLITEMS__test_collection_a_flags        (21)        // 54
 #define TSCH_TAG_ALLITEMS__test_collection_sequence       (1015)      // df1f
 #define TSCH_TAG_ALLITEMS__seq_flag                       (20)        // 50
 #define TSCH_TAG_ALLITEMS__seq_bool                       (21)        // 55
 #define TSCH_TAG_ALLITEMS__seq_uint8                      (22)        // 59
 #define TSCH_TAG_ALLITEMS__seq_uint16                     (23)        // 5d
 #define TSCH_TAG_ALLITEMS__seq_uint32                     (24)        // 61
 #define TSCH_TAG_ALLITEMS__seq_uint64                     (25)        // 65
 #define TSCH_TAG_ALLITEMS__seq_sint8                      (26)        // 69
 #define TSCH_TAG_ALLITEMS__seq_sint16                     (27)        // 6d
 #define TSCH_TAG_ALLITEMS__seq_sint32                     (28)        // 71
 #define TSCH_TAG_ALLITEMS__seq_sint64                     (29)        // 75
 #define TSCH_TAG_ALLITEMS__seq_float32                    (30)        // 7a
 #define TSCH_TAG_ALLITEMS__seq_float64                    (31)        // 7e
 #define TSCH_TAG_ALLITEMS__seq_utf8                       (32)        // 8201
 #define TSCH_TAG_ALLITEMS__seq_blob                       (33)        // 8601
 #define TSCH_TAG_ALLITEMS__seq_collection                 (34)        // 8b01
 #define TSCH_TAG_ALLITEMS__seq_collection_value           (1)         // 05
 #define TSCH_TAG_ALLITEMS__seq_variadic                   (35)        // 8f01
 #define TSCH_TAG_ALLITEMS__seq_variadic_value             (1)         // 05
 #define TSCH_TAG_ALLITEMS__test_variadic                  (80)        // c302
 #define TSCH_TAG_ALLITEMS__test_variadic_a_flag           (1000)      // a01f
 #define TSCH_TAG_ALLITEMS__test_variadic_a_bool           (1001)      // a51f
 #define TSCH_TAG_ALLITEMS__test_variadic_a_uint           (1002)      // a91f
 #define TSCH_TAG_ALLITEMS__test_variadic_a_sint           (1003)      // ad1f
 #define TSCH_TAG_ALLITEMS__test_variadic_a_float32        (1004)      // b21f
 #define TSCH_TAG_ALLITEMS__test_variadic_a_float64        (1007)      // be1f
 #define TSCH_TAG_ALLITEMS__test_variadic_a_utf8           (1005)      // b61f
 #define TSCH_TAG_ALLITEMS__test_variadic_a_blob           (1006)      // ba1f
 #define TSCH_TAG_ALLITEMS__test_variadic_a_uint16         (1008)      // c11f
 #define TSCH_TAG_ALLITEMS__test_variadic_a_uint32         (1009)      // c51f
 #define TSCH_TAG_ALLITEMS__test_variadic_a_uint8          (1010)      // c91f
 #define TSCH_TAG_ALLITEMS__test_variadic_a_sint16         (1011)      // cd1f
 #define TSCH_TAG_ALLITEMS__test_variadic_a_sint32         (1012)      // d11f
 #define TSCH_TAG_ALLITEMS__test_variadic_a_sint8          (1013)      // d51f
 #define TSCH_TAG_ALLITEMS__test_variadic_a_sequence       (20)        // 51
 #define TSCH_TAG_ALLITEMS__test_variadic_a_flags          (21)        // 54
 #define TSCH_TAG_ALLITEMS__test_variadic_a_collections    (22)        // 5b


#endif // _ALLITEMS_H_
