#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_input_table.h"
#include "m_Do/m_Do_hd_controller.h"
#include "m_Do/m_Do_hd_fs.h"
#include <cstring>

// HD: this file is new. A map joins a controller, the file with the actions and the contexts that are entered.
// The game has one map.

int g_inputLayout = -1;
f32 g_inputTime;
dInputMap_c* g_inputMaps[8];

namespace SRInput {

void nextFrame();

// stands in while a map has no controller, nothing is ever pressed on it
class Controller_Dummy : public Controller {
public:
    virtual ~Controller_Dummy() {}
    virtual int getKind() { return KIND_NONE_e; }
    virtual bool isConnected() { return false; }
    virtual void read(dInputMap_c* i_map, Button* i_buttons, int i_buttonNum, Axis* i_axes,
                      int i_axisNum, f32 i_time);
    virtual void poll() {}
};

void Controller_Dummy::read(dInputMap_c* i_map, Button* i_buttons, int i_buttonNum, Axis* i_axes,
                            int i_axisNum, f32 i_time) {
    g_inputTime += i_time;
    for (int i = 0; i < i_buttonNum; i++) {
        i_buttons[i].update(false);
    }
    for (int i = 0; i < i_axisNum; i++) {
        i_axes[i].clear();
    }
    i_map->update(i_time);
}

}  // namespace SRInput

static SRInput::Controller_Dummy l_dummyController;

static void* allocMemory(u32 i_size, s32 i_align) {
    return MEMAllocFromDefaultHeapEx(i_size, i_align);
}

static void freeMemory(void* i_memory) {
    MEMFreeToDefaultHeap(i_memory);
}

dInputMap_c::dInputMap_c(int i_index) {
    mIndex = i_index;
    mTable = NULL;
    mTop = NULL;
    mController = &l_dummyController;
    g_inputMaps[i_index] = this;
    mVersion = 0;
    mLayout = 0;
}

void dInputMap_c::deleteTable() {
    if (mTable != NULL) {
        freeMemory(mTable);
        mTable = NULL;
    }
}

dInputMap_c::~dInputMap_c() {
    deleteTable();
    g_inputMaps[mIndex] = NULL;
}

SRInput::Controller* dInputMap_getPad(dInputMap_c* i_map) {
    if (i_map == NULL || i_map->mController == &l_dummyController) {
        return NULL;
    }
    return i_map->mController;
}

// gives back the one before
SRInput::Controller* dInputMap_c::setController(SRInput::Controller* i_controller) {
    SRInput::Controller* old = mController;
    if (i_controller == NULL) {
        i_controller = &l_dummyController;
    }
    mController = i_controller;
    return old != &l_dummyController ? old : NULL;
}

int dInputMap_c::getLayoutNum() const {
    if (mTable != NULL) {
        return mTable->mLayoutNum;
    }
    return 1;
}

void dInputMap_c::setLayout(int i_layout) {
    if (i_layout < getLayoutNum()) {
        mLayout = i_layout;
    }
}

void dInputMap_c::findContext(dInputContextRef_c* o_context, const char* i_name) {
    dInputTable_c* table = mTable;
    o_context->mVersion = mVersion;
    if (table != NULL) {
        int num = table->mContextNum;
        dInputContext_c* contexts = table->mContexts;
        for (int i = 0; i < num; i++) {
            dInputContext_c* context = &contexts[i];
            if (strcmp(i_name, context->mName) == 0) {
                o_context->mContext = context;
                return;
            }
        }
    }
    o_context->mContext = NULL;
}

// which actions work, after a context was entered or left. The others are let go without notice.
void dInputMap_c::updateActive() {
    int num = mTable->mActionNum;
    dInputState_c* actions = mTable->mActions;
    for (int i = 0; i < num; i++) {
        actions[i].field_0xa &= ~dInputState_c::ACTIVE_e;
    }

    for (dInputContextNode_c* node = mTop; node != NULL; node = node->mNext) {
        dInputContext_c* context = node->mRef.mContext;
        context->setActive();
        if (context->isExclusive()) {
            break;
        }
    }

    num = mTable->mActionNum;
    actions = mTable->mActions;
    for (int i = 0; i < num; i++) {
        if (!(actions[i].field_0xa & dInputState_c::ACTIVE_e)) {
            actions[i].mButton = 0;
        }
    }
}

void dInputMap_c::enter(dInputContextRef_c* i_context) {
    dInputContext_c* context = i_context->get();
    if (context == NULL) {
        return;
    }

    dInputContextNode_c* node = (dInputContextNode_c*)allocMemory(sizeof(dInputContextNode_c), 4);
    node->mRef = *i_context;
    node->mNext = mTop;
    mTop = node;

    if (context->isExclusive()) {
        updateActive();
    } else {
        context->setActive();
    }
}

// the pointer that leads to it
dInputContextNode_c** dInputMap_c::findNode(dInputContext_c* i_context) {
    for (dInputContextNode_c** link = &mTop; *link != NULL; link = &(*link)->mNext) {
        if ((*link)->mRef.mContext == i_context) {
            return link;
        }
    }
    return NULL;
}

void dInputMap_c::leave(dInputContextRef_c* i_context) {
    dInputContext_c* context = i_context->get();
    if (context == NULL) {
        return;
    }

    dInputContextNode_c** link = findNode(context);
    if (link != NULL) {
        dInputContextNode_c* node = *link;
        *link = node->mNext;
        node->mNext = NULL;
        freeMemory(node);
    }
    updateActive();
}

// entered, and no exclusive context above it
bool dInputMap_c::isActive(dInputContextRef_c* i_context) {
    dInputContext_c* context = i_context->get();
    if (context != NULL) {
        for (dInputContextNode_c* node = mTop; node != NULL; node = node->mNext) {
            if (node->mRef.mContext == context) {
                return true;
            }
            if (node->mRef.mContext->isExclusive()) {
                break;
            }
        }
    }
    return false;
}

void dInputMap_c::read(f32 i_time) {
    g_inputLayout = mLayout;
    for (dInputContextNode_c* node = mTop; node != NULL; node = node->mNext) {
        dInputContext_c* context = node->mRef.mContext;
        int num = context->mActionNum;
        dInputState_c** actions = context->mActions;
        for (int i = 0; i < num; i++) {
            actions[i]->clearChange();
        }
        if (context->isExclusive()) {
            break;
        }
    }
    mController->read(this, mTable->mButtons, mTable->mButtonNum, mTable->mAxes, mTable->mAxisNum, i_time);
}

void dInputMap_updateAll(f32 i_time) {
    f32 start = g_inputTime;
    SRInput::nextFrame();
    for (int i = 0; i < 8; i++) {
        dInputMap_c* map = g_inputMaps[i];
        if (map != NULL && map->mTable != NULL) {
            g_inputTime = start;
            map->mController->pollOnce();
            map->read(i_time);
        }
    }
    g_inputTime = start + i_time;
}

// takes the memory over
bool dInputMap_c::setTable(dInputTable_c* i_table) {
    mVersion++;
    deleteTable();
    mTable = i_table;
    g_inputTime = 0.0f;
    if (!i_table->resolve()) {
        return false;
    }

    if (mLayout >= getLayoutNum()) {
        setLayout(0);
    }

    bool isActive = true;
    for (dInputContextNode_c* node = mTop; node != NULL; node = node->mNext) {
        findContext(&node->mRef, node->mRef.mName);
        if (isActive) {
            dInputContext_c* context = node->mRef.mContext;
            context->setActive();
            isActive = !context->isExclusive();
        }
    }
    return true;
}

bool dInputMap_c::load(const char* i_path) {
    FSClient client;
    FSCmdBlock block;
    void* table = NULL;

    FSAddClient(&client, FS_ERROR_FLAG_ALL);
    FSInitCmdBlock(&block);

    s32 handle;
    if (FSOpenFile(&client, &block, i_path, "r", &handle, FS_ERROR_FLAG_ALL) == 0) {
        FSStat stat;
        if (FSGetStatFile(&client, &block, handle, &stat, FS_ERROR_FLAG_ALL) == 0) {
            table = allocMemory(stat.mSize, 0x40);
            if (FSReadFile(&client, &block, table, 1, stat.mSize, handle, 0, FS_ERROR_FLAG_ALL) != stat.mSize) {
                MEMFreeToDefaultHeap(table);
                table = NULL;
            }
        }
        FSCloseFile(&client, &block, handle, FS_ERROR_FLAG_ALL);
    }
    FSDelClient(&client, FS_ERROR_FLAG_ALL);

    if (table != NULL) {
        if (setTable((dInputTable_c*)table)) {
            return true;
        }
        deleteTable();
    }
    return false;
}

void dInputMap_c::find(dInputAction_c* o_action, const char* i_name) {
    dInputTable_c* table = mTable;
    o_action->mVersion = mVersion;
    if (table != NULL) {
        int num = table->mActionNum;
        dInputState_c* actions = table->mActions;
        for (int i = 0; i < num; i++) {
            dInputState_c* action = &actions[i];
            if (strcmp(i_name, action->mName) == 0) {
                o_action->mState = action;
                return;
            }
        }
    }
    o_action->mState = &g_inputNullState;
}

void dInputMap_c::findSet(dInputSetRef_c* o_set, const char* i_name) {
    dInputTable_c* table = mTable;
    o_set->mVersion = mVersion;
    if (table != NULL) {
        int num = table->mSetNum;
        dInputSet_c* sets = table->mSets;
        for (int i = 0; i < num; i++) {
            dInputSet_c* set = &sets[i];
            if (strcmp(i_name, set->mName) == 0) {
                o_set->mSet = set;
                return;
            }
        }
    }
    o_set->mSet = NULL;
}

void dInputMap_findScale(dInputMap_c* i_map, dInputScaleRef_c* o_scale, const char* i_name) {
    dInputTable_c* table = i_map->mTable;
    o_scale->mVersion = i_map->mVersion;
    if (table != NULL) {
        int num = table->mFactorNum;
        dInputFactor_c* factors = table->mFactors;
        for (int i = 0; i < num; i++) {
            dInputFactor_c* factor = &factors[i];
            if (strcmp(i_name, factor->mName) == 0) {
                o_scale->mScale = factor;
                return;
            }
        }
    }
    o_scale->mScale = NULL;
}

// The controllers call this once for each of their samples.
void dInputMap_c::update(f32 i_time) {
    for (dInputContextNode_c* node = mTop; node != NULL; node = node->mNext) {
        dInputContext_c* context = node->mRef.mContext;
        dInputValue_c** values = context->mValues;
        for (int i = 0, num = context->mValueNum; i < num; i++) {
            values[i]->update(i_time);
        }
        dInputTrigger_c** triggers = context->mTriggers;
        for (int i = 0, num = context->mTriggerNum; i < num; i++) {
            triggers[i]->update();
        }
        dInputState_c** actions = context->mActions;
        for (int i = 0, num = context->mActionNum; i < num; i++) {
            actions[i]->update();
        }
        if (context->isExclusive()) {
            break;
        }
    }

    dInputSet_c* sets = mTable->mSets;
    for (int i = 0, num = mTable->mSetNum; i < num; i++) {
        sets[i].update();
    }
}
