#ifndef D_BG_D_BG_W_HF_H
#define D_BG_D_BG_W_HF_H

#include "d/d_bg_w_sv.h"

// HD: a height field
class dBgWHf : public dBgWSv {
public:
    void MakeBlckMinMaxY(int, f32*, f32*);
    void MakeBlckBndY(int, f32*, f32*);
    void MakeNodeTreeRpY(int);
    void MakeNodeTreeGrpRpY(int);
    void MakeNodeTreeY();
    void MoveHeight();

    virtual ~dBgWHf() {}
    virtual void CalcPlane();
    virtual void ClassifyPlane();

private:
    /* 0xC8 */ f32 mGridSize;
    /* 0xCC */ u16* mpTriNo;  // the triangles, row by row
    /* 0xD0 */ int mColumnNum;
    /* 0xD4 */ int mRowNum;
};

#endif /* D_BG_D_BG_W_HF_H */
