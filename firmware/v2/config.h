#pragma once
/* ============================================================================
 * DS22Lite v2 —— 板级配置 dispatcher
 *
 * v2 复用同一套 src/，各板差异全部落在 boards/<id>_config.h 与
 * boards/<id>_board.h。build.py --board <id> 通过 -D 选中对应板，
 * 不传则默认 DS22Lite（行为与单板时期完全一致）。
 *
 * 引脚编号沿用框架规则：两位数 = 端口*10 + 位号（32 = P3.2）。
 * ==========================================================================*/
#if defined(BOARD_DS17LITE)
    #include "boards/DS17Lite_config.h"
#elif defined(BOARD_DS21LITE)
    #include "boards/DS21Lite_config.h"
#else
    #include "boards/DS22Lite_config.h"
#endif
