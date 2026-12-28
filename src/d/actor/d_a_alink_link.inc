/**
 * d_a_alink_link.inc
 * General Player Human action handling
 */

#include "JSystem/J3DGraphBase/J3DDrawBuffer.h"
#include "d/actor/d_a_alink.h"
#include "d/actor/d_a_canoe.h"
#include "d/actor/d_a_kytag05.h"
#include "d/actor/d_a_tag_mstop.h"
#include "d/actor/d_a_tag_mhint.h"

bool daAlink_c::checkNoSubjectModeCamera() {
    return dCam_getBody()->Type() == dCam_getBody()->GetCameraTypeFromCameraName("Rotary") ||
           dCam_getBody()->Type() == dCam_getBody()->GetCameraTypeFromCameraName("Rampart2") ||
           dCam_getBody()->Type() == dCam_getBody()->GetCameraTypeFromCameraName("Allay") ||
           dCam_getBody()->Type() == dCam_getBody()->GetCameraTypeFromCameraName("AllayR") ||
           dCam_getBody()->Type() == dCam_getBody()->GetCameraTypeFromCameraName("AllayR2") ||
           dCam_getBody()->Type() == dCam_getBody()->GetCameraTypeFromCameraName("AllayS") ||
           checkCargoCarry() ||
           dCam_getBody()->Type() == dCam_getBody()->GetCameraTypeFromCameraName("StreetP") ||
           dCam_getBody()->Type() == dCam_getBody()->GetCameraTypeFromCameraName("Street");
}

bool daAlink_c::acceptSubjectModeChange() {
    return dCam_getBody()->ChangeModeOK(4) &&
           !checkNoSubjectModeCamera() &&
           !checkAttentionLock() &&
           !checkHorseLieAnime() &&
           !checkEventRun() &&
           !checkModeFlg(0x310040) &&
           (checkNoUpperAnime() || checkHorseTiredAnime() || checkGrabAnime() || checkWolfGrabAnime()) &&
           !(checkWolf() && checkWolfWaitSlipPolygon() && mLinkAcch.ChkGroundHit());
}

int daAlink_c::checkSubjectAction() {
    if (acceptSubjectModeChange()) {
        onResetFlg0(RFLG0_UNK_4000000);

        if (dComIfGp_checkCameraAttentionStatus(field_0x317c, 0x1000)) {
            mSight.setDraw(FALSE, 0);  // HD: new

            if (checkModeFlg(0x400)) {
                if (checkCanoeRide()) {
                    return procCanoeSubjectivityInit();
                } else if (checkBoardRide()) {
                    return procBoardSubjectivityInit();
                } else {
                    return procHorseSubjectivityInit();
                }
            }

            if (checkModeFlg(0x20000)) {
                return procWolfRopeSubjectivityInit();
            }

            if (checkModeFlg(0x40000)) {
                return procCoSwimSubjectivityInit();
            }

            return procCoSubjectivityInit();
        }
    }

    return 0;
}

s16 daAlink_c::checkBodyAngleX(s16 i_angle) {
    if (checkWolf() || mProcID == PROC_PEEP_SUBJECTIVITY || mProcID == PROC_HOOKSHOT_WALL_SHOOT) {
        return i_angle;
    }

    Vec sp2C = { 0.0f, 0.0f, 0.0f };
    f32 var_f31 = 0.5f * mHeight;
    sp2C.y = var_f31;

    cXyz backbone1_pos;
    mDoMtx_multVecZero(mpLinkModel->getAnmMtx(1), &backbone1_pos);
    cXyz check_pos;

    if (i_angle >= 0) {
        sp2C.z = 25.0f;
    } else {
        sp2C.z = -25.0f;
    }

    mDoMtx_stack_c::transS(backbone1_pos);
    concatMagneBootMtx();
    mDoMtx_stack_c::ZXYrotM(i_angle, shape_angle.y, 0);
    mDoMtx_stack_c::multVec(&sp2C, &check_pos);

    if (commonLineCheck(&backbone1_pos, &check_pos)) {
        cXyz dist = check_pos - mLinkLinChk.GetCross();
        multVecMagneBootInvMtx(&dist);

        current.pos.x -= dist.x;
        current.pos.z -= dist.z;
    }

    return i_angle;
}

// HD: the sight is a cursor on the screen. Link turns towards the place it points at, the stick and the lock-on button
// turn the camera, and a cursor near the edge of the picture takes the camera with it.
BOOL daAlink_c::setBodyAngleToCamera() {
    if ((!dComIfGp_checkCameraAttentionStatus(field_0x317c, 0x10) && dComIfGp_checkPlayerStatus0(0, 0x2000)) || mDemo.getDemoMode() == 14) {
        return 0;
    }

    s16 minAngle;
    if (!dComIfGp_checkPlayerStatus0(0, 0x202000) && mEquipItem == dItemNo_IRONBALL_e) {
        minAngle = -10000;
    } else {
        minAngle = -13000;
    }

    // the slow start of the aim is switched off here
    mAimStartTimer = 0;
    onNoResetFlg2(FLG2_AIM_STARTED);
    mSight.mAimState = 0;

    // the place in the world under the cursor
    f32 near = dComIfGd_getView()->near;
    f32 far = dComIfGd_getView()->far;
    f32 cursorX;
    f32 cursorY;
    f32 depth;
    if (mSight.field_0x81 == 0 && (!checkHookshotItem(mEquipItem) || mSight.field_0x80 > 0)) {
        cursorX = 0.0f;
        cursorY = 0.0f;
        depth = 1.0f;
    } else {
        const dInputStick_c& cursor = l_aimCursorAction.get()->getStick();
        cursorX = cursor.x;
        cursorY = cursor.y;
        mDoLib_cursorTo2D(&cursorX, &cursorY);
        depth = (f32)mSightDepth / 16777215.0f;
    }

    f32 distance = (2.0f * far * near) / ((far - near) * (2.0f * depth - 1.0f) - (far + near));
    if (distance < -280.0f) {
        mSightDistance = distance;
    } else if (mSightDistance > -280.0f) {
        mSightDistance = -280.0f;
    }
    mDoLib_2Dto3D(cursorX, cursorY, -mSightDistance, &mSightPos);

    cXyz eye;
    if (checkWolf()) {
        eye.set(current.pos.x, field_0x3834.y, current.pos.z);
    } else {
        mDoMtx_multVecZero(mpLinkModel->getAnmMtx(1), &eye);
    }

    cXyz direction = mSightPos - eye;
    bool isAtActor = false;
    if (checkNoUpperAnime()) {
        fopAc_ac_c* actor = NULL;
        if (checkNoResetFlg3(FLG3_BOOMERANG_ATN_KEEP) || checkBoomerangThrowAnime()) {
            actor = mThrowBoomerangAcKeep.getActor();
        }

        if (actor == NULL && (checkNoResetFlg3(FLG3_COPY_ROD_ATN_KEEP) || checkCopyRodThrowAnime())) {
            actor = mCopyRodAcKeep.getActor();
        }

        if (actor != NULL) {
            direction = actor->eyePos - eye;
            isAtActor = true;
        }
    }

    multVecMagneBootInvMtx(&direction);
    direction.y -= 40.0f;

    s16 angleX = mBodyAngle.x;
    if (isAtActor) {
        cLib_addCalcAngleS2(&shape_angle.y, direction.atan2sX_Z(), 4, 0x1000);

        if (!checkNotItemSinkLimit() || angleX <= 0 || angleX <= mBodyAngle.x) {
            cLib_addCalcAngleS2(&angleX, direction.atan2sY_XZ(), 4, 0x1000);
        }
    } else if (dComIfGp_checkCameraAttentionStatus(field_0x317c, 0x10) && !dComIfGp_checkPlayerStatus0(0, 0x2000) && !checkNoResetFlg2(FLG2_AIM_STARTED)) {
        shape_angle.y = direction.atan2sX_Z();
        angleX = direction.atan2sY_XZ();
        mAimStartTimer = 15;
        onNoResetFlg2(FLG2_AIM_STARTED);
    } else if (mSight.mAimState != 0) {
        cLib_addCalcAngleS2(&shape_angle.y, mCameraAngleY, 4, 0x1000);
        cLib_addCalcAngleS2(&angleX, checkBoomerangCatchAnime() ? (s16)0 : mCameraAngleX, 4, 0x1000);
    } else {
        if (!checkBoomerangCatchAnime()) {
            cLib_addCalcAngleS2(&shape_angle.y, direction.atan2sX_Z(), 4, 0x1000);
        }

        if (!checkNotItemSinkLimit() || angleX <= 0 || angleX <= mBodyAngle.x) {
            cLib_addCalcAngleS2(&angleX, checkBoomerangCatchAnime() ? (s16)0 : direction.atan2sY_XZ(), 4, 0x1000);
        }

        if (mAimStartTimer != 0) {
            mAimStartTimer--;
        }
    }

    if (checkNotItemSinkLimit() && angleX > 0) {
        cLib_addCalcAngleS(&angleX, 0, 5, 0x1000, 0x400);
    }

    mBodyAngle.x = cLib_minMaxLimit<s16>(angleX, minAngle, 10000);
    checkBodyAngleX(mBodyAngle.x);

    if (isAtActor) {
        mCameraAngleX = mBodyAngle.x;
        mCameraAngleY = shape_angle.y;
        field_hd_0x342e = 0;
        field_hd_0x342c = 0;
    } else if (dComIfGp_checkCameraAttentionStatus(field_0x317c, 0x10)) {
        if (!checkEndResetFlg2(ERFLG2_UNK_4)) {
            offNoResetFlg3(FLG3_UNK_2);
        }

        field_0x310e = mCameraAngleX;
        field_0x3110 = mCameraAngleY;
        onEndResetFlg2(ERFLG2_UNK_20);

        f32 speed = checkWolfEyeUp() ? 0.6f : 1.0f;
        if (dComIfGp_checkPlayerStatus0(0, 0x200000)) {
            speed /= dComIfGp_getCameraZoomScale(field_0x317c);
        }

        if (l_aimCursorAction.get()->checkHold()) {
            field_hd_0x3432 = 30;
        } else if (field_hd_0x3432 != 0) {
            field_hd_0x3432--;
        }

        const dInputStick_c& pivot = l_aimPivotAction.get()->getStick();
        f32 pivotX = pivot.x;
        f32 pivotY = pivot.y;
        if (!g_rvlEnableExtraFramebufferCopy || g_mapNotMirrored) {
            pivotX = -pivotX;
        }

        bool isLockon = l_lockonAction.get()->checkHold();
        bool canPivot = mAimStartTimer == 0 && field_hd_0x3432 != 0 && !isLockon;

        if (isLockon || (l_aimPivotAction.get()->checkHold() && canPivot)) {
            mCameraAngleX = mCameraAngleX / 1.4f;
            pivotY *= 0.5f;
        }

        if (pivotY != 0.0f) {
            if (canPivot) {
                mCameraAngleX = mCameraAngleX + pivotY * speed * 400.0f;
            }
        } else {
            mAimStartTimer = 0;
        }

        if (pivotX != 0.0f) {
            if (canPivot) {
                mCameraAngleY = mCameraAngleY + pivotX * speed * 600.0f;
            }
        } else {
            mAimStartTimer = 0;
        }

        f32 edge = fabsf(cursorX);
        if (dComIfGp_checkPlayerStatus0(0, 0x2000) && field_hd_0x3432 != 0 && edge > 0.5f) {
            bool isMirrored = g_rvlEnableExtraFramebufferCopy && !g_mapNotMirrored;
            f32 side = (cursorX > 0.0f) == isMirrored ? 1.0f : -1.0f;
            mCameraAngleY += (s16)((edge - 0.5f) * 2.0f * speed * side * 600.0f);
        }
    } else {
        field_hd_0x342e = 0;
        field_hd_0x342c = 0;
    }

    mCameraAngleX = cLib_minMaxLimit<s16>(mCameraAngleX, minAngle, 10000);

    // the original asks for the button here and does nothing with it
    if (dComIfGp_checkPlayerStatus0(0, 0x2000)) {
        lockonButton();
    } else if (!checkBoomerangThrowAnime() && !checkCopyRodThrowAnime()) {
        if (!lockonButton() || mProcID == PROC_HAWK_SUBJECT || dComIfGp_checkPlayerStatus1(0, 0x2010000) ||
            ((checkReinRide() || checkCanoeRide()) && mEquipItem == dItemNo_BOOMERANG_e))
        {
            lockonButton();
        }
    }

    if (mSight.field_0x81 == 0 || dComIfGp_checkPlayerStatus0(0, 0x202000)) {
        shape_angle.y = mCameraAngleY;
        mBodyAngle.x = mCameraAngleX;
        checkBodyAngleX(mBodyAngle.x);
    }

    return 1;
}

void daAlink_c::setSubjectMode() {
    dComIfGp_setPlayerStatus0(0, 0x2000);
    mSight.setDraw(false, 0);
    seStartSystem(Z2SE_SUBJ_VIEW_IN);
    field_hd_0x3432 = 30;
}

// HD: Link can walk while he aims from his eyes
void daAlink_c::setSubjectMoveAnime(f32 i_stillMorf) {
    if (checkZeroSpeedF()) {
        onModeFlg(1);

        if (field_0x2f98 != 3) {
            field_0x2f98 = 3;
        }

        current.angle.y = shape_angle.y - 0x4000;

        if (field_0x2f8c != 0) {
            setSingleAnimeBaseSpeed(ANM_ATN_WAIT_RIGHT, 0.0f, i_stillMorf);
        }
    } else {
        offModeFlg(1);
        setBlendAtnMoveAnime(-1.0f);
    }
}

// HD: the body turns towards the camera, the feet keep their direction
void daAlink_c::keepSubjectAngle() {
    s16 angle = shape_angle.y;
    shape_angle.y = mCameraAngleY;
    mBodyAngle.y = angle - mCameraAngleY;
}

BOOL daAlink_c::subjectCancelTrigger() {
    return false;  // HD: only the do button and the item leave the view
}

BOOL daAlink_c::checkSubjectEnd(BOOL i_isPlaySe) {
    setDoStatus(BUTTON_STATUS_BACK);

    if (checkEventRun() || checkEquipAnime() || doTrigger() || checkSetItemTrigger(dItemNo_HAWK_EYE_e) || subjectCancelTrigger() || checkEndResetFlg0(ERFLG0_FORCE_SUBJECT_CANCEL) || dComIfGp_checkCameraAttentionStatus(field_0x317c, 0x2000)) {
        if (i_isPlaySe) {
            seStartSystem(Z2SE_SUBJ_VIEW_OUT);
        }

        mDoTriggerTimer = -1;
        onResetFlg0(RFLG0_UNK_10000000);
        return true;
    }

    return false;
}

void daAlink_c::searchPeepObj(fopAc_ac_c* i_actor, void* i_data) {
    if (fopAcM_GetName(i_actor) == fpcNm_KYTAG05_e) {
        f32 var_f31 = current.pos.abs2(i_actor->current.pos);
        if (var_f31 < field_0x3478) {
            field_0x3478 = var_f31;
            fopAc_ac_c** var_r29 = (fopAc_ac_c**)i_data;
            *var_r29 = i_actor;
        }
    }
}

static int daAlink_searchPeepObj(fopAc_ac_c* i_actor, void* i_data) {
    daAlink_getAlinkActorClass()->searchPeepObj(i_actor, i_data);
    return 0;
}

int daAlink_c::procCoSubjectivityInit() {
    commonProcInit(PROC_SUBJECTIVITY);
    if (checkZeroSpeedF()) {
        onModeFlg(1);
    }

    setSubjectMode();
    mPrevAngleY = shape_angle.y;

    if (checkWolf()) {
        setSingleAnimeWolfBaseSpeed(WANM_WAIT, 0.0f, 3.0f);
    } else {
        setSingleAnimeBaseSpeed(ANM_WAIT, 0.0f, 3.0f);
    }

    field_0x2fe4 = shape_angle.y;
    return 1;
}

int daAlink_c::procCoSubjectivity() {
    if (checkMagneBootsOn()) {
        camera_process_class* view = dComIfGp_getCamera(field_0x317c);
        cXyz direction = view->view.lookat.center - view->view.lookat.eye;
        mDoMtx_multVecSR(mMagneBootInvMtx, &direction, &direction);
        mMoveAngle = mStickAngle + direction.atan2sX_Z();
    }

    onResetFlg0(RFLG0_UNK_4000000);

    if ((checkWolf() && checkWolfGroundSpecialMode()) || (!checkWolf() && checkGroundSpecialMode())) {
        return 1;
    }

    if (checkSubjectEnd(FALSE) || (dComIfGp_checkPlayerStatus0(0, 0x200000) && checkSetItemTrigger(dItemNo_HAWK_EYE_e))) {
        seStartSystem(Z2SE_SUBJ_VIEW_OUT);
        checkWaitAction();
        return 1;
    }

    setTalkStatus();
    if (orderTalk(1)) {
        return 1;
    }

    if (!checkWolf() && (checkItemAction() || checkItemChangeFromButton())) {
        if (checkUpperReadyThrowAnime()) {
            onNoResetFlg3(FLG3_UNK_2);
            mCameraAngleX = mBodyAngle.x;
        }

        return 1;
    }

    // HD: Link can walk in this view
    if (checkWolf() ? checkNextActionWolf(0) : checkNextAction(0)) {
        return 1;
    }

    if (checkZeroSpeedF()) {
        onModeFlg(1);
        field_0x2f98 = 3;
        current.angle.y = shape_angle.y - 0x4000;

        if (field_0x2f8c != 0) {
            setSingleAnimeBaseSpeed(ANM_ATN_WAIT_RIGHT, 0.0f, 4.0f);
        }
    } else {
        offModeFlg(1);
        if (!checkWolf()) {
            setBlendAtnMoveAnime(-1.0f);
        }
    }

    shape_angle.y += mBodyAngle.y;
    setBodyAngleToCamera();
    field_0x2fe4 = mCameraAngleY;
    keepSubjectAngle();
    return 1;
}

int daAlink_c::procCoSwimSubjectivityInit() {
    commonProcInit(PROC_SWIM_SUBJECTIVITY);
    mNormalSpeed = 0.0f;

    setSubjectMode();

    if (checkWolf()) {
        setSingleAnimeWolfBaseSpeed(WANM_SWIM_WAIT, mpHIO->mWolf.mWlSwim.m.mIdleAnmSpeedWeak,
                                    mpHIO->mWolf.mWlSwim.m.mIdleInterp);
    } else {
        setSingleAnimeBaseSpeed(ANM_SWIM_WAIT, mpHIO->mSwim.m.mWaitAnmSpeed,
                                mpHIO->mSwim.m.mWaitInterpolation);
    }

    dComIfGp_setPlayerStatus0(0, 0x100000);
    mProcVar2.field_0x300c = 0;

    return 1;
}

int daAlink_c::procCoSwimSubjectivity() {
    onResetFlg0(RFLG0_UNK_4000000);
    setTalkStatus();

    if (orderTalk(1)) {
        return 1;
    }

    if (checkNoResetFlg0(FLG0_SWIM_UP)) {
        setSwimUpDownOffset();
    }

    if (checkSubjectEnd(FALSE)) {
        seStartSystem(Z2SE_SUBJ_VIEW_OUT);

        if (checkWolf()) {
            procWolfSwimWaitInit(0);
        } else {
            procSwimWaitInit(0);
        }
    } else {
        setBodyAngleToCamera();
    }

    return 1;
}

int daAlink_c::procCoPeepSubjectivityInit() {
    commonProcInit(PROC_PEEP_SUBJECTIVITY);
    mNormalSpeed = 0.0f;

    if (checkWolf()) {
        setSingleAnimeWolfBaseSpeed(WANM_WAIT, 0.0f, 3.0f);
    } else {
        setSingleAnimeBaseSpeed(ANM_WAIT, 0.0f, 3.0f);
    }

    onPlayerNoDraw();
    setSpecialGravity(0.0f, maxFallSpeed, 0);
    speed.y = 0.0f;
    dComIfGp_setPlayerStatus0(0, 0x2000);
    field_0x3478 = 10000000.0f;
    mProcVar2.field_0x300c = shape_angle.y;

    return 1;
}

int daAlink_c::procCoPeepSubjectivity() {
    if (doTriggerKeep() || itemTrigger()) {
        kytag05_class* peep = NULL;
        fopAcIt_Executor((fopAcIt_ExecutorFunc)daAlink_searchPeepObj, &peep);

        if (peep != NULL) {
            mPeepExitID = peep->getSceneListID();
        }

        if (dComIfGp_event_compulsory(this, NULL, 0xFFFF)) {
            startPeepChange();
        }
    }

    return 1;
}

u32 daAlink_c::checkBoardRide() const {
    return mRideStatus == RIDETYPE_BOARD;
}

u32 daAlink_c::checkCanoeRide() const {
    return mRideStatus == RIDETYPE_CANOE;
}

u32 daAlink_c::checkHorseRide() const {
    return mRideStatus == RIDETYPE_HORSE;
}

MtxP daAlink_c::getLeftItemMatrix() {
    return mpLinkModel->getAnmMtx(mLeftItemJntNo);
}

u32 daAlink_c::checkBoarRide() const {
    return mRideStatus == RIDETYPE_BOAR;
}

u32 daAlink_c::checkSpinnerRide() const {
    return mRideStatus == RIDETYPE_SPINNER;
}

MtxP daAlink_c::getLeftHandMatrix() {
    return mpLinkModel->getAnmMtx(mLeftHandJntNo);
}

MtxP daAlink_c::getRightHandMatrix() {
    return mpLinkModel->getAnmMtx(mRightHandJntNo);
}

void daAlink_c::onSceneChangeArea(u8 i_exitID, u8 i_exitDirection, fopAc_ac_c* i_scexAc) {
    mExitID = i_exitID;
    mExitDirection = i_exitDirection;
    mpScnChg = (daScex_c*)i_scexAc;
}

MtxP daAlink_c::getRightItemMatrix() {
    return mpLinkModel->getAnmMtx(mRightItemJntNo);
}

u32 daAlink_c::checkPlayerNoDraw() {
    return dComIfGp_checkCameraAttentionStatus(field_0x317c, 2) ||
           checkNoResetFlg0(FLG0_PLAYER_NO_DRAW);
}

daAlink_c::daAlink_c()
    // HD: clears the models of the held item
    : mHeldItemModel(NULL),
      mpHookTipModel(NULL),
      field_0x0710(NULL),
      field_0x0714(NULL),
      mpItemModelData(NULL),
      mAimCursor("AimCursor"),
      mSight("AimCursor"),
      mAnmHeap3(0),
      mAnmHeap4(0),
      mFaceBtpHeap(0x800),
      mFaceBtkHeap(0x400),
      mFaceBckHeap(0xC00),
      mAnmHeap9(0x800),
      mIsTouchMetamorphose(0),
      field_hd_0x3968(-1.0f)
{
    // HD: turns on the inputs of the game itself
    static dHdUiHandle_c inGame("InGame");
    g_dHdUiMgr->regist(&inGame);

    if (l_playerMovementAction.mState == NULL) {
        initInputActions();
    }
}
