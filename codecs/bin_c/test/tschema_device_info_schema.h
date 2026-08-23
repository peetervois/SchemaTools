
/* produced with command:
 $ schemacheck.py --C full codecs/bin_c/test/device_info.schema --out-path codecs/bin_c/test/
*/

#ifndef _TSCHEMA_DEVICE_INFO_H_
#define _TSCHEMA_DEVICE_INFO_H_

#include "tschema_iterator.h"

   extern const tsch_blob_t tschema_device_info_flatrows;

   extern const tsch_size_t tschema_device_info_maxtag;

 #define TSCH_NAM_DEVICE_INFO_                             (0)
 #define TSCH_NAM_DEVICE_INFO__info                        (46)
 #define TSCH_NAM_DEVICE_INFO__info_msglen                 (68)
 #define TSCH_NAM_DEVICE_INFO__info_name                   (75)
 #define TSCH_NAM_DEVICE_INFO__info_version                (171)
 #define TSCH_NAM_DEVICE_INFO__info_serial                 (132)
 #define TSCH_NAM_DEVICE_INFO__info_vendor                 (164)
 #define TSCH_NAM_DEVICE_INFO__info_schtxt                 (111)
 #define TSCH_NAM_DEVICE_INFO__info_schurl                 (118)
 #define TSCH_NAM_DEVICE_INFO__info_slice                  (144)
 #define TSCH_NAM_DEVICE_INFO__info_slice_id               (39)
 #define TSCH_NAM_DEVICE_INFO__info_slice_orig             (85)
 #define TSCH_NAM_DEVICE_INFO__info_slice_size             (139)
 #define TSCH_NAM_DEVICE_INFO__info_slice_data             (23)
 #define TSCH_NAM_DEVICE_INFO__info_schbin                 (97)
 #define TSCH_NAM_DEVICE_INFO__info_schbin_schrow          (104)
 #define TSCH_NAM_DEVICE_INFO__info_schbin_schrow_idx      (42)
 #define TSCH_NAM_DEVICE_INFO__info_schbin_schrow_item     (51)
 #define TSCH_NAM_DEVICE_INFO__info_schbin_schrow_type     (154)
 #define TSCH_NAM_DEVICE_INFO__info_schbin_schrow_sub      (150)
 #define TSCH_NAM_DEVICE_INFO__info_schbin_schrow_next     (80)
 #define TSCH_NAM_DEVICE_INFO__info_schbin_schrow_name     (75)
 #define TSCH_NAM_DEVICE_INFO__info_schbin_schrow_desc     (28)
 #define TSCH_NAM_DEVICE_INFO__info_schbin_schrow_slice    (144)
 #define TSCH_NAM_DEVICE_INFO__info_search                 (125)
 #define TSCH_NAM_DEVICE_INFO__info_search_master          (61)
 #define TSCH_NAM_DEVICE_INFO__info_search_found           (33)
 #define TSCH_NAM_DEVICE_INFO__info_search_mask            (56)
 #define TSCH_NAM_DEVICE_INFO__info_uart                   (159)
 #define TSCH_NAM_DEVICE_INFO__info_uart_address           (1)
 #define TSCH_NAM_DEVICE_INFO__info_uart_baud              (9)
 #define TSCH_NAM_DEVICE_INFO__info_uart_parity            (90)
 #define TSCH_NAM_DEVICE_INFO__info_uart_serial            (132)
 #define TSCH_NAM_DEVICE_INFO__info_bootload               (14)
 #define TSCH_NAM_DEVICE_INFO__info_bootload_serial        (132)

 #define TSCH_DSC_DEVICE_INFO_                             (0)
 #define TSCH_DSC_DEVICE_INFO__info                        (116)
 #define TSCH_DSC_DEVICE_INFO__info_msglen                 (2566)
 #define TSCH_DSC_DEVICE_INFO__info_name                   (522)
 #define TSCH_DSC_DEVICE_INFO__info_version                (585)
 #define TSCH_DSC_DEVICE_INFO__info_serial                 (536)
 #define TSCH_DSC_DEVICE_INFO__info_vendor                 (557)
 #define TSCH_DSC_DEVICE_INFO__info_schtxt                 (1054)
 #define TSCH_DSC_DEVICE_INFO__info_schurl                 (635)
 #define TSCH_DSC_DEVICE_INFO__info_slice                  (2742)
 #define TSCH_DSC_DEVICE_INFO__info_slice_id               (3272)
 #define TSCH_DSC_DEVICE_INFO__info_slice_orig             (984)
 #define TSCH_DSC_DEVICE_INFO__info_slice_size             (3144)
 #define TSCH_DSC_DEVICE_INFO__info_slice_data             (3079)
 #define TSCH_DSC_DEVICE_INFO__info_schbin                 (2521)
 #define TSCH_DSC_DEVICE_INFO__info_schbin_schrow          (875)
 #define TSCH_DSC_DEVICE_INFO__info_schbin_schrow_idx      (3321)
 #define TSCH_DSC_DEVICE_INFO__info_schbin_schrow_item     (3045)
 #define TSCH_DSC_DEVICE_INFO__info_schbin_schrow_type     (3112)
 #define TSCH_DSC_DEVICE_INFO__info_schbin_schrow_sub      (2907)
 #define TSCH_DSC_DEVICE_INFO__info_schbin_schrow_next     (2990)
 #define TSCH_DSC_DEVICE_INFO__info_schbin_schrow_name     (602)
 #define TSCH_DSC_DEVICE_INFO__info_schbin_schrow_desc     (475)
 #define TSCH_DSC_DEVICE_INFO__info_schbin_schrow_slice    (2799)
 #define TSCH_DSC_DEVICE_INFO__info_search                 (794)
 #define TSCH_DSC_DEVICE_INFO__info_search_master          (2012)
 #define TSCH_DSC_DEVICE_INFO__info_search_found           (2189)
 #define TSCH_DSC_DEVICE_INFO__info_search_mask            (1080)
 #define TSCH_DSC_DEVICE_INFO__info_uart                   (59)
 #define TSCH_DSC_DEVICE_INFO__info_uart_address           (2304)
 #define TSCH_DSC_DEVICE_INFO__info_uart_baud              (2352)
 #define TSCH_DSC_DEVICE_INFO__info_uart_parity            (1)
 #define TSCH_DSC_DEVICE_INFO__info_uart_serial            (696)
 #define TSCH_DSC_DEVICE_INFO__info_bootload               (826)
 #define TSCH_DSC_DEVICE_INFO__info_bootload_serial        (2857)

 #define TSCH_TAG_DEVICE_INFO_                             (0)         // 00
 #define TSCH_TAG_DEVICE_INFO__info                        (0)         // 03
 #define TSCH_TAG_DEVICE_INFO__info_msglen                 (1)         // 05
 #define TSCH_TAG_DEVICE_INFO__info_name                   (2)         // 0a
 #define TSCH_TAG_DEVICE_INFO__info_version                (3)         // 0e
 #define TSCH_TAG_DEVICE_INFO__info_serial                 (4)         // 11
 #define TSCH_TAG_DEVICE_INFO__info_vendor                 (5)         // 16
 #define TSCH_TAG_DEVICE_INFO__info_schtxt                 (6)         // 1a
 #define TSCH_TAG_DEVICE_INFO__info_schurl                 (7)         // 1e
 #define TSCH_TAG_DEVICE_INFO__info_slice                  (8)         // 23
 #define TSCH_TAG_DEVICE_INFO__info_slice_id               (4)         // 11
 #define TSCH_TAG_DEVICE_INFO__info_slice_orig             (2)         // 09
 #define TSCH_TAG_DEVICE_INFO__info_slice_size             (3)         // 0d
 #define TSCH_TAG_DEVICE_INFO__info_slice_data             (1)         // 06
 #define TSCH_TAG_DEVICE_INFO__info_schbin                 (9)         // 27
 #define TSCH_TAG_DEVICE_INFO__info_schbin_schrow          (1)         // 07
 #define TSCH_TAG_DEVICE_INFO__info_schbin_schrow_idx      (7)         // 1d
 #define TSCH_TAG_DEVICE_INFO__info_schbin_schrow_item     (1)         // 05
 #define TSCH_TAG_DEVICE_INFO__info_schbin_schrow_type     (4)         // 11
 #define TSCH_TAG_DEVICE_INFO__info_schbin_schrow_sub      (5)         // 15
 #define TSCH_TAG_DEVICE_INFO__info_schbin_schrow_next     (6)         // 19
 #define TSCH_TAG_DEVICE_INFO__info_schbin_schrow_name     (2)         // 0a
 #define TSCH_TAG_DEVICE_INFO__info_schbin_schrow_desc     (3)         // 0e
 #define TSCH_TAG_DEVICE_INFO__info_schbin_schrow_slice    (8)         // 23
 #define TSCH_TAG_DEVICE_INFO__info_search                 (10)        // 2b
 #define TSCH_TAG_DEVICE_INFO__info_search_master          (1)         // 05
 #define TSCH_TAG_DEVICE_INFO__info_search_found           (2)         // 09
 #define TSCH_TAG_DEVICE_INFO__info_search_mask            (3)         // 0d
 #define TSCH_TAG_DEVICE_INFO__info_uart                   (11)        // 2f
 #define TSCH_TAG_DEVICE_INFO__info_uart_address           (1)         // 05
 #define TSCH_TAG_DEVICE_INFO__info_uart_baud              (2)         // 09
 #define TSCH_TAG_DEVICE_INFO__info_uart_parity            (3)         // 0d
 #define TSCH_TAG_DEVICE_INFO__info_uart_serial            (4)         // 11
 #define TSCH_TAG_DEVICE_INFO__info_bootload               (12)        // 33
 #define TSCH_TAG_DEVICE_INFO__info_bootload_serial        (1)         // 05


#endif // _DEVICE_INFO_H_
