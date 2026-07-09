/**
 * @file drv_tds.h
 * @brief TDS(溶解性固体总量)传感器驱动 - 土壤养分检测
 *
 * 土壤养分参考:
 *   <200ppm  → 缺肥
 *   200-500  → 适中
 *   500-1000 → 充足
 *   >1000    → 过浓(烧根风险)
 */

#ifndef __DRV_TDS_H__
#define __DRV_TDS_H__

typedef enum {
    NUTRIENT_LOW,
    NUTRIENT_MODERATE,
    NUTRIENT_GOOD,
    NUTRIENT_EXCESSIVE
} nutrient_level_t;

unsigned int    tds_dev_init(void);
unsigned int    tds_read_raw(void);
float           tds_read_ppm(float temperature);
nutrient_level_t tds_evaluate_nutrient(float tds_ppm);
const char     *tds_nutrient_str(nutrient_level_t level);

#endif
