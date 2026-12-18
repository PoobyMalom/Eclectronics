// The only place HAL interrupt callbacks land. They overwrite the HAL's weak
// C definitions, so they must be extern "C". Keep them short: forward to the
// owning driver, which sets flags or starts the next transfer.

#include "board.hpp"

extern "C" {

void HAL_SPI_TxCpltCallback(SPI_HandleTypeDef* h)
{
    board::lcd.onTxComplete(h);
}

void HAL_SPI_ErrorCallback(SPI_HandleTypeDef* h)
{
    board::lcd.onTxError(h);
}

}  // extern "C"
