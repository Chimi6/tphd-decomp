#ifndef D_D_HD_ERROR_H
#define D_D_HD_ERROR_H

// HD: errors that the system's window shows, asked for once a frame. True while the game has to
// wait. The names are ours.

namespace nn {
class Result;
}

bool dHdError_checkDisc();
bool dHdError_checkPad();
void dHdError_setResult(const nn::Result& i_result);  // of the figures: shown with the next check
bool dHdError_checkResult();

#endif /* D_D_HD_ERROR_H */
