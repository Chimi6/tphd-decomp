/**
 * d_bg_w_hf.cpp
 * HD: collision of a height field: a grid of vertices of which only the heights change
 */

#include "d/dolzel.h"  // IWYU pragma: keep

#include "d/d_bg_w_hf.h"
#include "SSystem/SComponent/c_bg_s_chk.h"

static inline void clearForMinMaxY(cM3dGAab& io_box) {
    io_box.GetMinP()->y = 1000000000.0f;
    io_box.GetMaxP()->y = -1000000000.0f;
}

static inline void setMinY(cM3dGAab& io_box, f32 i_y) {
    if (io_box.GetMinP()->y > i_y) {
        io_box.GetMinP()->y = i_y;
    }
}

static inline void setMaxY(cM3dGAab& io_box, f32 i_y) {
    if (io_box.GetMaxP()->y < i_y) {
        io_box.GetMaxP()->y = i_y;
    }
}

static inline void setMinMaxY(cM3dGAab& io_box, f32 i_y) {
    setMinY(io_box, i_y);
    setMaxY(io_box, i_y);
}

// the planes of the triangles from the heights of their corners: the rows of triangles that point
// up and down take turns
void dBgWHf::CalcPlane() {
    if (pm_vtx_tbl == NULL) {
        return;
    }

    cBgD_Tri_t* tri_tbl = pm_bgd->m_t_tbl;
    bool is_odd = false;
    int no = 0;
    for (int row = 0; row < mRowNum * 2; row++) {
        for (int i = 0; i < mColumnNum; i++) {
            int tri_no = mpTriNo[no++];
            cBgD_Tri_t* tri = &tri_tbl[tri_no];
            cBgD_Vtx_t* vtx0 = &pm_vtx_tbl[tri->m_vtx_idx0];
            cBgD_Vtx_t* vtx1 = &pm_vtx_tbl[tri->m_vtx_idx1];
            cBgD_Vtx_t* vtx2 = &pm_vtx_tbl[tri->m_vtx_idx2];
            Vec normal;
            normal.y = mGridSize;
            if (!is_odd) {
                normal.x = vtx1->y - vtx0->y;
                normal.z = vtx1->y - vtx2->y;
            } else {
                normal.x = vtx0->y - vtx1->y;
                normal.z = vtx2->y - vtx1->y;
            }
            pm_tri[tri_no].m_plane.SetupNP0(normal, *vtx0);
        }
        is_odd = !is_odd;
    }
}

// every triangle of a height field is ground
void dBgWHf::ClassifyPlane() {
    if (pm_vtx_tbl == NULL) {
        return;
    }

    for (int i = 0; i < pm_bgd->m_b_num; i++) {
        pm_blk[i].m_wall_idx = 0xFFFF;
        pm_blk[i].m_roof_idx = 0xFFFF;
        pm_blk[i].m_gnd_idx = 0xFFFF;
        int prev = 0xFFFF;

        int start = pm_bgd->m_b_tbl[i].field_0x0;
        int end;
        if (i != pm_bgd->m_b_num - 1) {
            end = pm_bgd->m_b_tbl[i + 1].field_0x0 - 1;
        } else {
            end = pm_bgd->m_t_num - 1;
        }

        for (int j = start; j <= end; j++) {
            BlckConnect(&pm_blk[i].m_gnd_idx, &prev, j);
        }
    }
}

void dBgWHf::MakeBlckMinMaxY(int i_vtx, f32* o_min, f32* o_max) {
    f32 y = pm_vtx_tbl[i_vtx].y;
    if (*o_min > y) {
        *o_min = y;
    }
    if (*o_max < y) {
        *o_max = y;
    }
}

void dBgWHf::MakeBlckBndY(int i_blck, f32* o_min, f32* o_max) {
    int start = pm_bgd->m_b_tbl[i_blck].field_0x0;
    int end;
    if (i_blck != pm_bgd->m_b_num - 1) {
        end = pm_bgd->m_b_tbl[i_blck + 1].field_0x0 - 1;
    } else {
        end = pm_bgd->m_t_num - 1;
    }

    *o_min = 1000000000.0f;
    *o_max = -1000000000.0f;
    for (int i = start; i <= end; i++) {
        MakeBlckMinMaxY(pm_bgd->m_t_tbl[i].m_vtx_idx0, o_min, o_max);
        MakeBlckMinMaxY(pm_bgd->m_t_tbl[i].m_vtx_idx1, o_min, o_max);
        MakeBlckMinMaxY(pm_bgd->m_t_tbl[i].m_vtx_idx2, o_min, o_max);
    }
    *o_min -= 1.0f;
    *o_max += 1.0f;
}

void dBgWHf::MakeNodeTreeRpY(int i_node) {
    cBgD_Tree_t* tree = &pm_bgd->m_tree_tbl[i_node];

    if (tree->m_flag & 1) {
        int blck = tree->m_id[0];
        if (blck != 0xFFFF) {
            MakeBlckBndY(blck, &pm_node_tree[i_node].GetMinP()->y, &pm_node_tree[i_node].GetMaxP()->y);
        }
    } else {
        clearForMinMaxY(pm_node_tree[i_node]);

        for (int i = 0; i < 8; i++) {
            if (tree->m_id[i] != 0xFFFF) {
                MakeNodeTreeRpY(tree->m_id[i]);
                setMinMaxY(pm_node_tree[i_node], pm_node_tree[tree->m_id[i]].GetMinY());
                setMinMaxY(pm_node_tree[i_node], pm_node_tree[tree->m_id[i]].GetMaxY());
            }
        }
    }
}

void dBgWHf::MakeNodeTreeGrpRpY(int i_grp) {
    if (pm_bgd->m_g_tbl[i_grp].m_tree_idx != 0xFFFF) {
        MakeNodeTreeRpY(pm_bgd->m_g_tbl[i_grp].m_tree_idx);
        setMinY(pm_grp[i_grp].m_aab, pm_node_tree[pm_bgd->m_g_tbl[i_grp].m_tree_idx].GetMinY());
        setMaxY(pm_grp[i_grp].m_aab, pm_node_tree[pm_bgd->m_g_tbl[i_grp].m_tree_idx].GetMaxY());
    }

    int child = pm_bgd->m_g_tbl[i_grp].m_first_child;
    while (child != 0xFFFF) {
        MakeNodeTreeGrpRpY(child);
        setMinY(pm_grp[i_grp].m_aab, pm_grp[child].m_aab.GetMinY());
        setMaxY(pm_grp[i_grp].m_aab, pm_grp[child].m_aab.GetMaxY());
        child = pm_bgd->m_g_tbl[child].m_next_sibling;
    }
}

void dBgWHf::MakeNodeTreeY() {
    if (pm_vtx_tbl == NULL) {
        for (int i = 0; i < pm_bgd->m_g_num; i++) {
            if (pm_bgd->m_g_tbl[i].m_parent == 0xFFFF) {
                m_rootGrpIdx = i;
                return;
            }
        }
    } else {
        for (int i = 0; i < pm_bgd->m_g_num; i++) {
            clearForMinMaxY(pm_grp[i].m_aab);
        }

        // the root is known after the first time
        if (m_rootGrpIdx == 0xFFFF) {
            for (int i = 0; i < pm_bgd->m_g_num; i++) {
                if (pm_bgd->m_g_tbl[i].m_parent == 0xFFFF) {
                    m_rootGrpIdx = i;
                    MakeNodeTreeGrpRpY(i);
                    return;
                }
            }
        } else {
            MakeNodeTreeGrpRpY(m_rootGrpIdx);
        }
    }
}

// the heights of the vertices are new
void dBgWHf::MoveHeight() {
    OnMoveFlag();
    if (!ChkLock()) {
        CalcPlane();
        ClassifyPlane();
        MakeNodeTreeY();
    }
}
