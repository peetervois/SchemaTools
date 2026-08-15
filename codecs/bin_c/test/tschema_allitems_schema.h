
/* produced with command:
 $ schemacheck.py --C=no-desc test/allitems.schema --out-path codecs/bin_c/test/
*/

#ifndef _TSCHEMA_ALLITEMS_H_
#define _TSCHEMA_ALLITEMS_H_

#include "tschema_codec.h"

   extern const tsch_blob_t tschema_allitems_flatrows;

   extern const tsch_size_t tschema_allitems_maxtag;

 #define TSCH_NAM_ALLITEMS_                              (0)
 #define TSCH_NAM_ALLITEMS__test_flag                    (99)
 #define TSCH_NAM_ALLITEMS__test_bool                    (73)
 #define TSCH_NAM_ALLITEMS__test_uint                    (145)
 #define TSCH_NAM_ALLITEMS__test_sint                    (135)
 #define TSCH_NAM_ALLITEMS__test_float32                 (109)
 #define TSCH_NAM_ALLITEMS__test_utf8                    (155)
 #define TSCH_NAM_ALLITEMS__test_blob                    (63)
 #define TSCH_NAM_ALLITEMS__test_float64                 (122)
 #define TSCH_NAM_ALLITEMS__test_collection              (83)
 #define TSCH_NAM_ALLITEMS__test_collection_a_flag       (15)
 #define TSCH_NAM_ALLITEMS__test_collection_a_bool       (8)
 #define TSCH_NAM_ALLITEMS__test_collection_a_uint       (49)
 #define TSCH_NAM_ALLITEMS__test_collection_a_sint       (42)
 #define TSCH_NAM_ALLITEMS__test_collection_a_float32    (22)
 #define TSCH_NAM_ALLITEMS__test_collection_a_float64    (32)
 #define TSCH_NAM_ALLITEMS__test_collection_a_utf8       (56)
 #define TSCH_NAM_ALLITEMS__test_collection_a_blob       (1)
 #define TSCH_NAM_ALLITEMS__test_variadic                (165)
 #define TSCH_NAM_ALLITEMS__test_variadic_a_flag         (15)
 #define TSCH_NAM_ALLITEMS__test_variadic_a_bool         (8)
 #define TSCH_NAM_ALLITEMS__test_variadic_a_uint         (49)
 #define TSCH_NAM_ALLITEMS__test_variadic_a_sint         (42)
 #define TSCH_NAM_ALLITEMS__test_variadic_a_float32      (22)
 #define TSCH_NAM_ALLITEMS__test_variadic_a_float64      (32)
 #define TSCH_NAM_ALLITEMS__test_variadic_a_utf8         (56)
 #define TSCH_NAM_ALLITEMS__test_variadic_a_blob         (1)

 #define TSCH_DSC_ALLITEMS_                              (0)
 #define TSCH_DSC_ALLITEMS__test_flag                    (0)
 #define TSCH_DSC_ALLITEMS__test_bool                    (0)
 #define TSCH_DSC_ALLITEMS__test_uint                    (0)
 #define TSCH_DSC_ALLITEMS__test_sint                    (0)
 #define TSCH_DSC_ALLITEMS__test_float32                 (0)
 #define TSCH_DSC_ALLITEMS__test_utf8                    (0)
 #define TSCH_DSC_ALLITEMS__test_blob                    (0)
 #define TSCH_DSC_ALLITEMS__test_float64                 (0)
 #define TSCH_DSC_ALLITEMS__test_collection              (0)
 #define TSCH_DSC_ALLITEMS__test_collection_a_flag       (0)
 #define TSCH_DSC_ALLITEMS__test_collection_a_bool       (0)
 #define TSCH_DSC_ALLITEMS__test_collection_a_uint       (0)
 #define TSCH_DSC_ALLITEMS__test_collection_a_sint       (0)
 #define TSCH_DSC_ALLITEMS__test_collection_a_float32    (0)
 #define TSCH_DSC_ALLITEMS__test_collection_a_float64    (0)
 #define TSCH_DSC_ALLITEMS__test_collection_a_utf8       (0)
 #define TSCH_DSC_ALLITEMS__test_collection_a_blob       (0)
 #define TSCH_DSC_ALLITEMS__test_variadic                (0)
 #define TSCH_DSC_ALLITEMS__test_variadic_a_flag         (0)
 #define TSCH_DSC_ALLITEMS__test_variadic_a_bool         (0)
 #define TSCH_DSC_ALLITEMS__test_variadic_a_uint         (0)
 #define TSCH_DSC_ALLITEMS__test_variadic_a_sint         (0)
 #define TSCH_DSC_ALLITEMS__test_variadic_a_float32      (0)
 #define TSCH_DSC_ALLITEMS__test_variadic_a_float64      (0)
 #define TSCH_DSC_ALLITEMS__test_variadic_a_utf8         (0)
 #define TSCH_DSC_ALLITEMS__test_variadic_a_blob         (0)

 #define TSCH_TAG_ALLITEMS_                              (0)         // 00
 #define TSCH_TAG_ALLITEMS__test_flag                    (1000)      // a01f
 #define TSCH_TAG_ALLITEMS__test_bool                    (1001)      // a51f
 #define TSCH_TAG_ALLITEMS__test_uint                    (1002)      // a91f
 #define TSCH_TAG_ALLITEMS__test_sint                    (1003)      // ad1f
 #define TSCH_TAG_ALLITEMS__test_float32                 (1004)      // b21f
 #define TSCH_TAG_ALLITEMS__test_utf8                    (1005)      // b61f
 #define TSCH_TAG_ALLITEMS__test_blob                    (1006)      // ba1f
 #define TSCH_TAG_ALLITEMS__test_float64                 (1007)      // be1f
 #define TSCH_TAG_ALLITEMS__test_collection              (10)        // 2b
 #define TSCH_TAG_ALLITEMS__test_collection_a_flag       (1000)      // a01f
 #define TSCH_TAG_ALLITEMS__test_collection_a_bool       (1001)      // a51f
 #define TSCH_TAG_ALLITEMS__test_collection_a_uint       (1002)      // a91f
 #define TSCH_TAG_ALLITEMS__test_collection_a_sint       (1003)      // ad1f
 #define TSCH_TAG_ALLITEMS__test_collection_a_float32    (1004)      // b21f
 #define TSCH_TAG_ALLITEMS__test_collection_a_float64    (1007)      // be1f
 #define TSCH_TAG_ALLITEMS__test_collection_a_utf8       (1005)      // b61f
 #define TSCH_TAG_ALLITEMS__test_collection_a_blob       (1006)      // ba1f
 #define TSCH_TAG_ALLITEMS__test_variadic                (80)        // c302
 #define TSCH_TAG_ALLITEMS__test_variadic_a_flag         (1000)      // a01f
 #define TSCH_TAG_ALLITEMS__test_variadic_a_bool         (1001)      // a51f
 #define TSCH_TAG_ALLITEMS__test_variadic_a_uint         (1002)      // a91f
 #define TSCH_TAG_ALLITEMS__test_variadic_a_sint         (1003)      // ad1f
 #define TSCH_TAG_ALLITEMS__test_variadic_a_float32      (1004)      // b21f
 #define TSCH_TAG_ALLITEMS__test_variadic_a_float64      (1007)      // be1f
 #define TSCH_TAG_ALLITEMS__test_variadic_a_utf8         (1005)      // b61f
 #define TSCH_TAG_ALLITEMS__test_variadic_a_blob         (1006)      // ba1f


#endif // _ALLITEMS_H_
