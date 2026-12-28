#pragma once
/* ============================================================================
 * DS22Lite v2 —— 键表 / 灯表 dispatcher
 *
 * 实际内容在 boards/<id>_board.h，由 build.py --board 选中的 -D 决定。
 * 默认（不传 --board）= DS22Lite，与单板时期一致。
 * ==========================================================================*/
#if defined(BOARD_DS17LITE)
    #include "boards/DS17Lite_board.h"
#elif defined(BOARD_DS21LITE)
    #include "boards/DS21Lite_board.h"
#else
    #include "boards/DS22Lite_board.h"
#endif
