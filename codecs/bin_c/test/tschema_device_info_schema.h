
/* produced with command:
 $ ./schemacheck.py --C=full codecs/bin_c/test/device_info.schema --out-path=codecs/bin_c/test/
*/

#ifndef _TAUSCHEMA_DEVICE_INFO_H_
#define _TAUSCHEMA_DEVICE_INFO_H_

#include "tauschema_codec.h"

   extern const uint8_t tauschema_device_info_flatrows[];
   extern const tsch_size_t tauschema_device_info_flatsize;

   extern const tsch_size_t tauschema_device_info_maxtag;

 #define TAUSCH_NAM_DEVICE_INFO_                     (0)
 #define TAUSCH_NAM_DEVICE_INFO__info                (15)
 #define TAUSCH_NAM_DEVICE_INFO__info_slice          (87)
 #define TAUSCH_NAM_DEVICE_INFO__info_slice_orig     (42)
 #define TAUSCH_NAM_DEVICE_INFO__info_slice_size     (82)
 #define TAUSCH_NAM_DEVICE_INFO__info_slice_data     (1)
 #define TAUSCH_NAM_DEVICE_INFO__info_schrow         (54)
 #define TAUSCH_NAM_DEVICE_INFO__info_schrow_item    (20)
 #define TAUSCH_NAM_DEVICE_INFO__info_schrow_idx     (11)
 #define TAUSCH_NAM_DEVICE_INFO__info_schrow_name    (32)
 #define TAUSCH_NAM_DEVICE_INFO__info_schrow_desc    (6)
 #define TAUSCH_NAM_DEVICE_INFO__info_schrow_type    (97)
 #define TAUSCH_NAM_DEVICE_INFO__info_schrow_sub     (93)
 #define TAUSCH_NAM_DEVICE_INFO__info_schrow_next    (37)
 #define TAUSCH_NAM_DEVICE_INFO__info_msglen         (25)
 #define TAUSCH_NAM_DEVICE_INFO__info_name           (32)
 #define TAUSCH_NAM_DEVICE_INFO__info_version        (109)
 #define TAUSCH_NAM_DEVICE_INFO__info_serial         (75)
 #define TAUSCH_NAM_DEVICE_INFO__info_vendor         (102)
 #define TAUSCH_NAM_DEVICE_INFO__info_schtxt         (61)
 #define TAUSCH_NAM_DEVICE_INFO__info_schurl         (68)
 #define TAUSCH_NAM_DEVICE_INFO__info_schbin         (47)

 #define TAUSCH_DSC_DEVICE_INFO_                     (0)
 #define TAUSCH_DSC_DEVICE_INFO__info                (1)
 #define TAUSCH_DSC_DEVICE_INFO__info_slice          (444)
 #define TAUSCH_DSC_DEVICE_INFO__info_slice_orig     (79)
 #define TAUSCH_DSC_DEVICE_INFO__info_slice_size     (909)
 #define TAUSCH_DSC_DEVICE_INFO__info_slice_data     (844)
 #define TAUSCH_DSC_DEVICE_INFO__info_schrow         (457)
 #define TAUSCH_DSC_DEVICE_INFO__info_schrow_item    (1248)
 #define TAUSCH_DSC_DEVICE_INFO__info_schrow_idx     (1219)
 #define TAUSCH_DSC_DEVICE_INFO__info_schrow_name    (306)
 #define TAUSCH_DSC_DEVICE_INFO__info_schrow_desc    (149)
 #define TAUSCH_DSC_DEVICE_INFO__info_schrow_type    (877)
 #define TAUSCH_DSC_DEVICE_INFO__info_schrow_sub     (706)
 #define TAUSCH_DSC_DEVICE_INFO__info_schrow_next    (789)
 #define TAUSCH_DSC_DEVICE_INFO__info_msglen         (1037)
 #define TAUSCH_DSC_DEVICE_INFO__info_name           (202)
 #define TAUSCH_DSC_DEVICE_INFO__info_version        (283)
 #define TAUSCH_DSC_DEVICE_INFO__info_serial         (222)
 #define TAUSCH_DSC_DEVICE_INFO__info_vendor         (249)
 #define TAUSCH_DSC_DEVICE_INFO__info_schtxt         (412)
 #define TAUSCH_DSC_DEVICE_INFO__info_schurl         (345)
 #define TAUSCH_DSC_DEVICE_INFO__info_schbin         (41)

 #define TAUSCH_TAG_DEVICE_INFO_                     (0)         // 00
 #define TAUSCH_TAG_DEVICE_INFO__info                (0)         // 03
 #define TAUSCH_TAG_DEVICE_INFO__info_slice          (20)        // 53
 #define TAUSCH_TAG_DEVICE_INFO__info_slice_orig     (2)         // 09
 #define TAUSCH_TAG_DEVICE_INFO__info_slice_size     (3)         // 0d
 #define TAUSCH_TAG_DEVICE_INFO__info_slice_data     (1)         // 06
 #define TAUSCH_TAG_DEVICE_INFO__info_schrow         (21)        // 57
 #define TAUSCH_TAG_DEVICE_INFO__info_schrow_item    (1)         // 05
 #define TAUSCH_TAG_DEVICE_INFO__info_schrow_idx     (7)         // 1d
 #define TAUSCH_TAG_DEVICE_INFO__info_schrow_name    (2)         // 0b
 #define TAUSCH_TAG_DEVICE_INFO__info_schrow_desc    (3)         // 0f
 #define TAUSCH_TAG_DEVICE_INFO__info_schrow_type    (4)         // 11
 #define TAUSCH_TAG_DEVICE_INFO__info_schrow_sub     (5)         // 15
 #define TAUSCH_TAG_DEVICE_INFO__info_schrow_next    (6)         // 19
 #define TAUSCH_TAG_DEVICE_INFO__info_msglen         (1)         // 05
 #define TAUSCH_TAG_DEVICE_INFO__info_name           (2)         // 0b
 #define TAUSCH_TAG_DEVICE_INFO__info_version        (3)         // 0f
 #define TAUSCH_TAG_DEVICE_INFO__info_serial         (4)         // 13
 #define TAUSCH_TAG_DEVICE_INFO__info_vendor         (5)         // 17
 #define TAUSCH_TAG_DEVICE_INFO__info_schtxt         (6)         // 1b
 #define TAUSCH_TAG_DEVICE_INFO__info_schurl         (7)         // 1f
 #define TAUSCH_TAG_DEVICE_INFO__info_schbin         (8)         // 23


#endif // _DEVICE_INFO_H_
