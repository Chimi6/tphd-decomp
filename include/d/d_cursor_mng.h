#ifndef D_CURSOR_MNG_H
#define D_CURSOR_MNG_H

#include "JSystem/J2DGraph/J2DScreen.h"
#include "m_Do/m_Do_graphic.h"
#include "m_Re/m_Re_controller_pad.h"

class dCsr_mng_c {
public:
    struct csr_c;

    struct node_c {
        node_c() {
            m_prev = NULL;
            m_next = NULL;
        }
        virtual ~node_c() {}

        bool isLinked() const;
        BOOL set(u8 i_priority, u8, u16 i_mask);

        /* 0x00 */ u8 m_priority;
        /* 0x01 */ u8 field_0x01;
        /* 0x02 */ u16 m_mask;
        /* 0x04 */ node_c* m_prev;
        /* 0x08 */ node_c* m_next;
    };

    struct list_c {
        list_c() : m_root(NULL) {
        }

        virtual ~list_c(void) {}
        void entry(node_c* i_node);
        node_c* release(node_c* i_node);
        void release(u16 i_mask);
        BOOL isEntry(const node_c* i_node) const;

        /* 0x00 */ node_c* m_root;
    };

    struct obj_c : node_c {
        virtual u32 signature() const = 0;
        virtual BOOL isInside(s16 i_x, s16 i_y) = 0;
        virtual J2DPane* getPane() { return NULL; }  // HD: new, the pane that was hit
    };

    // HD: new, a rectangle on the screen
    struct boxObj_c : obj_c {
        virtual ~boxObj_c() {}
        virtual u32 signature() const {
            return 'box ';
        }
        virtual BOOL isInside(s16 i_x, s16 i_y);

        /* 0x10 */ s16 m_min_x;
        /* 0x12 */ s16 m_min_y;
        /* 0x14 */ s16 m_max_x;
        /* 0x16 */ s16 m_max_y;
    };

    // HD: new, a circle on the screen
    struct circleObj_c : obj_c {
        virtual ~circleObj_c() {}
        virtual u32 signature() const {
            return 'circ';
        }
        virtual BOOL isInside(s16 i_x, s16 i_y);

        /* 0x10 */ s16 m_x;
        /* 0x12 */ s16 m_y;
        /* 0x14 */ int m_radius2;  // squared
    };

    struct bloObj_c : obj_c {
        struct paneObj_c {
            paneObj_c(void) {
                m_handle = NULL;
                m_min_x = 0;
                m_min_y = 0;
                m_max_x = 0;
                m_max_y = 0;
            }
            virtual ~paneObj_c(void) {}

            /* 0x00 */ J2DPane* m_handle;
            /* 0x04 */ s16 m_min_x;
            /* 0x06 */ s16 m_min_y;
            /* 0x08 */ s16 m_max_x;
            /* 0x0A */ s16 m_max_y;
        };

        bloObj_c() {
            m_screen = 0;
            m_panes = NULL;
            m_pane_num = 0;
            m_is_calc = FALSE;
            m_pane_handle = NULL;
        }

        virtual ~bloObj_c(void);
        virtual u32 signature(void) const {
            return 'blo ';
        }
        virtual BOOL isInside(s16 i_x, s16 i_y);
        virtual J2DPane* getPane() { return m_pane_handle; }
        BOOL create(J2DScreen* i_screen, u16 i_mask, u8 i_priority, u8);
        void calc(void);
        void calcPaneObjNum(J2DPane* i_pane);
        void createPaneObj(paneObj_c** i_panes, J2DPane* i_pane);

        /* 0x10 */ J2DScreen* m_screen;
        /* 0x14 */ paneObj_c* m_panes;
        /* 0x18 */ u16 m_pane_num;
        /* 0x1A */ u8 m_is_calc;
        /* 0x1C */ J2DPane* m_pane_handle;
    };

    struct ccObj_c : obj_c {
        ccObj_c() { m_actor_id = -1; }  // no actor

        virtual ~ccObj_c(void);
        virtual u32 signature(void) const {
            return 'cc  ';
        }
        virtual BOOL isInside(s16, s16);
        void set(u16, u8, u8);

        /* 0x10 */ int m_actor_id;
    };

    struct csr_c : node_c {
        enum {
            // the bits of dInputState_c::mButton
            TOUCH_START_e = 0x2,
            TOUCH_END_e = 0x4,
            TOUCH_e = 0x1 | TOUCH_END_e,
        };

        csr_c(const char* i_action) : m_action(i_action) {
            m_touch_pane = NULL;
            field_0x20 = 0xFF;
            field_0x21 = 0;
            field_0x22 = 0;
            m_csr = NULL;
            m_pointed_obj = NULL;
        }
        virtual ~csr_c(void);
        BOOL set(mDoGph_gInf_c::csr_c* i_csr, u16, u8, u8);
        void updateTouchPane();
        bool isTouchEnd();
        bool isTouchEnd(J2DPane* i_pane);

        /* 0x10 */ dInputAction_c m_action;  // HD: new
        /* 0x1C */ J2DPane* m_touch_pane;    // HD: new, the pane where the touch began
        /* 0x20 */ u8 field_0x20;
        /* 0x21 */ u8 field_0x21;
        /* 0x22 */ u16 field_0x22;
        /* 0x24 */ mDoGph_gInf_c::csr_c* m_csr;
        /* 0x28 */ obj_c* m_pointed_obj;
    };

private:
    dCsr_mng_c() : is_csr_on(true) {
    }

    void update_(void);
    void releaseCsr_(csr_c* i_csr);
    void insideObjReleaseCheck_(void);

public:
    static void create(void);
    static void update(void);
    static void entryCsr(csr_c* i_csr);
    static void releaseCsr(csr_c* i_csr);
    static void entryObj(obj_c* i_obj);
    static void releaseObj(obj_c* i_obj);
    static void releaseObj(u16 i_mask);
    static void onCsr(void);
    static void offCsr(void);

    static dCsr_mng_c* m_myObj;

private:
    /* 0x00 */ list_c m_csr_list;
    /* 0x08 */ list_c m_obj_list;
    /* 0x10 */ bool is_csr_on;
};

#endif /* D_CURSOR_MNG_H */
