
/* produced with command:
 $ ./schemacheck.py --C=full codecs/bin_c/test/device_info.schema --out-path=codecs/bin_c/test/
*/

#ifndef _TSCHEMA_DEVICE_INFO_H_
#define _TSCHEMA_DEVICE_INFO_H_

#include "tschema_codec.h"

   extern const tsch_blob_t tschema_device_info_flatrows;

   extern const tsch_size_t tschema_device_info_maxtag;

 #define TSCH_NAM_DEVICE_INFO_                     (0)
 #define TSCH_NAM_DEVICE_INFO__info                (15)
 #define TSCH_NAM_DEVICE_INFO__info_slice          (87)
 #define TSCH_NAM_DEVICE_INFO__info_slice_orig     (42)
 #define TSCH_NAM_DEVICE_INFO__info_slice_size     (82)
 #define TSCH_NAM_DEVICE_INFO__info_slice_data     (1)
 #define TSCH_NAM_DEVICE_INFO__info_schrow         (54)
 #define TSCH_NAM_DEVICE_INFO__info_schrow_item    (20)
 #define TSCH_NAM_DEVICE_INFO__info_schrow_idx     (11)
 #define TSCH_NAM_DEVICE_INFO__info_schrow_name    (32)
 #define TSCH_NAM_DEVICE_INFO__info_schrow_desc    (6)
 #define TSCH_NAM_DEVICE_INFO__info_schrow_type    (97)
 #define TSCH_NAM_DEVICE_INFO__info_schrow_sub     (93)
 #define TSCH_NAM_DEVICE_INFO__info_schrow_next    (37)
 #define TSCH_NAM_DEVICE_INFO__info_msglen         (25)
 #define TSCH_NAM_DEVICE_INFO__info_name           (32)
 #define TSCH_NAM_DEVICE_INFO__info_version        (109)
 #define TSCH_NAM_DEVICE_INFO__info_serial         (75)
 #define TSCH_NAM_DEVICE_INFO__info_vendor         (102)
 #define TSCH_NAM_DEVICE_INFO__info_schtxt         (61)
 #define TSCH_NAM_DEVICE_INFO__info_schurl         (68)
 #define TSCH_NAM_DEVICE_INFO__info_schbin         (47)

 #define TSCH_DSC_DEVICE_INFO_                     (0)
 #define TSCH_DSC_DEVICE_INFO__info                (1)
 #define TSCH_DSC_DEVICE_INFO__info_slice          (444)
 #define TSCH_DSC_DEVICE_INFO__info_slice_orig     (79)
 #define TSCH_DSC_DEVICE_INFO__info_slice_size     (909)
 #define TSCH_DSC_DEVICE_INFO__info_slice_data     (844)
 #define TSCH_DSC_DEVICE_INFO__info_schrow         (457)
 #define TSCH_DSC_DEVICE_INFO__info_schrow_item    (1248)
 #define TSCH_DSC_DEVICE_INFO__info_schrow_idx     (1219)
 #define TSCH_DSC_DEVICE_INFO__info_schrow_name    (306)
 #define TSCH_DSC_DEVICE_INFO__info_schrow_desc    (149)
 #define TSCH_DSC_DEVICE_INFO__info_schrow_type    (877)
 #define TSCH_DSC_DEVICE_INFO__info_schrow_sub     (706)
 #define TSCH_DSC_DEVICE_INFO__info_schrow_next    (789)
 #define TSCH_DSC_DEVICE_INFO__info_msglen         (1037)
 #define TSCH_DSC_DEVICE_INFO__info_name           (202)
 #define TSCH_DSC_DEVICE_INFO__info_version        (283)
 #define TSCH_DSC_DEVICE_INFO__info_serial         (222)
 #define TSCH_DSC_DEVICE_INFO__info_vendor         (249)
 #define TSCH_DSC_DEVICE_INFO__info_schtxt         (412)
 #define TSCH_DSC_DEVICE_INFO__info_schurl         (345)
 #define TSCH_DSC_DEVICE_INFO__info_schbin         (41)

 #define TSCH_TLC(tag,lc) ( ((tag) <<2U ) + ((lc) &3U ) )

 #define TSCH_TLC_DEVICE_INFO_NONE                  TSCH_TLC(  0, 0 ) // 00
 #define TSCH_TLC_DEVICE_INFO__info_COLL            TSCH_TLC(  0, 3 ) // 03
 #define TSCH_TLC_DEVICE_INFO__info_slice_COLL      (20)        // 53
 #define TSCH_TLC_DEVICE_INFO__info_slice_orig_UINT (2)         // 09
 #define TSCH_TAG_DEVICE_INFO__info_slice_size_UINT (3)         // 0d
 #define TSCH_TAG_DEVICE_INFO__info_slice_data_BLOB (1)         // 06
 #define TSCH_TAG_DEVICE_INFO__info_schrow         (21)        // 57
 #define TSCH_TAG_DEVICE_INFO__info_schrow_item    (1)         // 05
 #define TSCH_TAG_DEVICE_INFO__info_schrow_idx     (7)         // 1d
 #define TSCH_TAG_DEVICE_INFO__info_schrow_name    (2)         // 0b
 #define TSCH_TAG_DEVICE_INFO__info_schrow_desc    (3)         // 0f
 #define TSCH_TAG_DEVICE_INFO__info_schrow_type    (4)         // 11
 #define TSCH_TAG_DEVICE_INFO__info_schrow_sub     (5)         // 15
 #define TSCH_TAG_DEVICE_INFO__info_schrow_next    (6)         // 19
 #define TSCH_TAG_DEVICE_INFO__info_msglen         (1)         // 05
 #define TSCH_TAG_DEVICE_INFO__info_name           (2)         // 0b
 #define TSCH_TAG_DEVICE_INFO__info_version        (3)         // 0f
 #define TSCH_TAG_DEVICE_INFO__info_serial         (4)         // 13
 #define TSCH_TAG_DEVICE_INFO__info_vendor         (5)         // 17
 #define TSCH_TAG_DEVICE_INFO__info_schtxt         (6)         // 1b
 #define TSCH_TAG_DEVICE_INFO__info_schurl         (7)         // 1f
 #define TSCH_TAG_DEVICE_INFO__info_schbin         (8)         // 23

#define TSCH_MAXTAG_DEVICE_INFO__info (21)

#define TSCH_FLAG_DEVICE_INFO__info_schrow         (0)        // 57
#define TSCH_FLAG_DEVICE_INFO__info_schrow_item    (1)         // 05
#define TSCH_FLAG_DEVICE_INFO__info_schrow_idx     (2)         // 1d
#define TSCH_FLAG_DEVICE_INFO__info_schrow_name    (3)         // 0b
#define TSCH_FLAG_DEVICE_INFO__info_schrow_desc    (4)         // 0f
#define TSCH_FLAG_DEVICE_INFO__info_schrow_type    (5)         // 11
#define TSCH_FLAG_DEVICE_INFO__info_schrow_sub     (6)         // 15

#endif // _DEVICE_INFO_H_
