/*
 * ntc_table.c
 *
 *  Created on: Jan 15, 2026
 *      Author: Yassin
 */

#include "ntc_table.h"

/* Table of ADC sum value, corresponding to temperature. Starting from higher value to lower.
   Next parameters had been used to build table:
     R1(T1): 10kOhm(25°С)
     R/T characteristics table used: EPCOS R/T:4901; B25/100:3950K
     Scheme: A
     Ra: 10kOhm
     U0/Uref: 3V/3V
*/
const temperature_table_entry_type termo_table[] PROGMEM = {
    40499, 40465, 40429, 40391, 40350, 40307, 40261, 40213,
    40161, 40106, 40048, 39987, 39922, 39853, 39781, 39704,
    39623, 39538, 39448, 39353, 39254, 39149, 39038, 38922,
    38801, 38674, 38539, 38399, 38252, 38098, 37938, 37770,
    37595, 37413, 37224, 37027, 36820, 36606, 36383, 36153,
    35914, 35666, 35410, 35145, 34872, 34591, 34291, 33983,
    33667, 33341, 33007, 32664, 32313, 31953, 31586, 31211,
    30834, 30450, 30060, 29663, 29261, 28851, 28436, 28017,
    27593, 27165, 26731, 26295, 25856, 25414, 24971, 24525,
    24077, 23630, 23182, 22734, 22280, 21827, 21376, 20927,
    20480, 20038, 19599, 19163, 18732, 18305, 17881, 17463,
    17049, 16641, 16239, 15841, 15450, 15065, 14686, 14314,
    13950, 13593, 13242, 12898, 12562, 12231, 11907, 11590,
    11280, 10977, 10677, 10384, 10098, 9819, 9547, 9282,
    9023, 8770, 8525, 8286, 8054, 7828, 7609, 7395,
    7188, 6985, 6788, 6597, 6411, 6231, 6055, 5883,
    5717, 5556, 5399, 5247, 5099, 4955, 4816, 4680,
    4549, 4421, 4297, 4176, 4060, 3946, 3836, 3729,
    3626, 3526, 3428, 3333, 3241, 3152, 3066, 2981,
    2900, 2821, 2744, 2670, 2598, 2529, 2462, 2396,
    2333, 2271, 2212, 2154, 2097, 2043, 1989, 1938,
    1887, 1839, 1791, 1745, 1700, 1657, 1615, 1574,
    1534, 1496, 1459, 1423, 1387, 1353, 1320, 1287,
    1256, 1226, 1196, 1167, 1138, 1111, 1084, 1058,
    1033, 1008, 985, 961, 939, 916, 895, 874,
    854, 834, 814, 796, 777, 760, 742, 725,
    709, 693, 677
};

// This function is calculating temperature in tenth of degree of Celsius
// depending on ADC sum value as input parameter.
int16_t calc_temperature(temperature_table_entry_type adcsum) {
  temperature_table_index_type l = 0;
  temperature_table_index_type r = (sizeof(termo_table) / sizeof(termo_table[0])) - 1;
  temperature_table_entry_type thigh = TEMPERATURE_TABLE_READ(r);

  // Checking for bound values
  if (adcsum <= thigh) {
    #ifdef TEMPERATURE_UNDER
      if (adcsum < thigh)
        return TEMPERATURE_UNDER;
    #endif
    return TEMPERATURE_TABLE_STEP * r + TEMPERATURE_TABLE_START;
  }
  temperature_table_entry_type tlow = TEMPERATURE_TABLE_READ(0);
  if (adcsum >= tlow) {
    #ifdef TEMPERATURE_OVER
      if (adcsum > tlow)
        return TEMPERATURE_OVER;
    #endif
    return TEMPERATURE_TABLE_START;
  }

  // Table lookup using binary search
  while ((r - l) > 1) {
    temperature_table_index_type m = (l + r) >> 1;
    temperature_table_entry_type mid = TEMPERATURE_TABLE_READ(m);
    if (adcsum > mid) {
      r = m;
    } else {
      l = m;
    }
  }
  temperature_table_entry_type vl = TEMPERATURE_TABLE_READ(l);
  if (adcsum >= vl) {
    return l * TEMPERATURE_TABLE_STEP + TEMPERATURE_TABLE_START;
  }
  temperature_table_entry_type vr = TEMPERATURE_TABLE_READ(r);
  temperature_table_entry_type vd = vl - vr;
  int16_t res = TEMPERATURE_TABLE_START + r * TEMPERATURE_TABLE_STEP;
  if (vd) {
    // Linear interpolation
    res -= ((TEMPERATURE_TABLE_STEP * (int32_t)(adcsum - vr) + (vd >> 1)) / vd);
  }
  return res;
}
