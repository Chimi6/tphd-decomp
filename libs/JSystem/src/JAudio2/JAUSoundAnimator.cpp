//
// Translation Unit: JAUSoundAnimator
//

#include "JSystem/JSystem.h" // IWYU pragma: keep

#include "JSystem/JAudio2/JAUSoundAnimator.h"
#include "JSystem/JAudio2/JAISoundHandles.h"
#include "JSystem/JAudio2/JAISoundStarter.h"
#include "JSystem/JAudio2/JASSoundParams.h"
#include <float.h>

int JAUSoundAnimation::getStartSoundIndex(f32 param_0) const {
    int i;
    for (i = 0; i < getNumSounds(); i++) {
        if (getSound(i)->field_0x04 >= param_0) {
            break;
        }
    }
    return i;
}

int JAUSoundAnimation::getEndSoundIndex(f32 param_0) const {
    int i;
    for (i = 0; i < getNumSounds(); i++) {
        if (getSound(i)->field_0x04 > param_0) {
            break;
        }
    }
    return i;
}

// HD: from here on new, see the class
void JAUSoundAnimator::ageSounds_() {
    for (int i = 0; i < handles_->getNumHandles(); i++) {
        JAISoundHandle& handle = (*handles_)[i];
        if (!handle) {
            continue;
        }
        if (handle->getAnimationState() == 1) {
            if (handle->hasLifeTime()) {
                handle->stop();
            } else if (((JAUSoundAnimationSound*)handle->getUserData())->stopsWhenAnimationChanges()) {
                handle->stop();
            } else {
                handle->setAnimationState(2);
            }
        }
    }
}

void JAUSoundAnimator::setAnimation(const JAUSoundAnimation* animation, bool reverse,
                                    f32 startFrame, f32 endFrame) {
    ageSounds_();
    animation_ = animation;
    if (animation_ != NULL) {
        reverse_ = reverse;
        loopCount_ = 0;

        if (reverse) {
            curSoundIndex_ = animation->getNumSounds() - 1;
            curSoundFrame_ = FLT_MAX;
        } else {
            curSoundIndex_ = 0;
            curSoundFrame_ = 0.0f;
        }
        startSoundFrame_ = startFrame;
        startSoundIndex_ = animation_->getStartSoundIndex(startFrame);
        endSoundFrame_ = endFrame;
        endSoundIndex_ = animation_->getEndSoundIndex(endFrame);
    }
}

void JAUSoundAnimator::startSoundInner_(const JGeometry::TVec3<f32>& pos, JAISoundStarter* starter,
                                        f32 speed) {
    const JAUSoundAnimationSound* animationSound = animation_->getSound(curSoundIndex_);
    if (reverse_) {
        curSoundIndex_--;
    } else {
        curSoundIndex_++;
    }

    JAISoundHandle* handle = handles_->getHandleUserData((uintptr_t)animationSound);
    if (handle == NULL) {
        handle = getFreeHandle(animationSound);
        if (handle == NULL) {
            return;
        }
    }

    if (playsSound(animationSound, pos, speed) &&
        starter->startSound(getSoundID(animationSound, pos, speed), handle, &pos) && *handle)
    {
        (*handle)->setUserData((uintptr_t)animationSound);
        (*handle)->setAnimationState(1);
        if (animationSound->setsLifeTime()) {
            (*handle)->setLifeTime(1, false);
        }
        modifySoundParams(&(*handle)->getAuxiliary().params_, animationSound, speed);
    }
}

void JAUSoundAnimator::updateSoundLifeTime_(f32 frame, f32 speed) {
    if (animation_ == NULL) {
        return;
    }

    for (int i = 0; i < handles_->getNumHandles(); i++) {
        JAISoundHandle& handle = (*handles_)[i];
        if (!handle || handle->getAnimationState() != 1) {
            continue;
        }

        JAUSoundAnimationSound* animationSound = (JAUSoundAnimationSound*)handle->getUserData();
        bool stopped = speed == 0.0f && animationSound->stopsWhenSpeedIsZero();
        modifySoundParams(&handle->getAuxiliary().params_, animationSound, speed);

        if (animationSound->setsLifeTime()) {
            if (stopped) {
                handle->pause(true);
            } else if (animationSound->isNoting(frame)) {
                handle->updateLifeTime(1);
                handle->pause(false);
            } else {
                handle->stop();
            }
        } else if (stopped) {
            handle->stop();
        } else if (animationSound->stopsWhenNoteOff() &&
                   animationSound->isNotingOff(frame, reverse_))
        {
            handle->stop();
        }
    }
}

void JAUSoundAnimator::updateAnimation(const JGeometry::TVec3<f32>& pos, JAISoundStarter* starter,
                                       f32 frame) {
    for (int i = 0; i < handles_->getNumHandles(); i++) {
        JAISoundHandle& handle = (*handles_)[i];
        if (handle && handle->isAnimated()) {
            handle->setPos(pos);
        }
    }

    if (animation_ == NULL || animation_->getNumSounds() == 0) {
        return;
    }

    if (starter == NULL) {
        starter = JASGlobalInstance<JAISoundStarter>::getInstance();
    }

    f32 speed = frame - curSoundFrame_;
    if (!reverse_) {
        if (speed < 0.0f) {
            speed += endSoundFrame_ - startSoundFrame_;
            while (curSoundIndex_ < endSoundIndex_) {
                startSoundInner_(pos, starter, speed);
            }
            curSoundIndex_ = startSoundIndex_;
            curSoundFrame_ = frame;
            if (loopCount_ < 0xFFFF) {
                loopCount_++;
            }
        }

        updateSoundLifeTime_(frame, speed);

        while (curSoundIndex_ < animation_->getNumSounds() &&
               animation_->getSound(curSoundIndex_)->isNotingOn(frame, false))
        {
            startSoundInner_(pos, starter, speed);
        }
    } else {
        if (speed > 0.0f) {
            speed -= endSoundFrame_ - startSoundFrame_;
            while (curSoundIndex_ >= startSoundIndex_) {
                startSoundInner_(pos, starter, speed);
            }
            curSoundIndex_ = endSoundIndex_ - 1;
            curSoundFrame_ = frame;
            if (loopCount_ < 0xFFFF) {
                loopCount_++;
            }
        }

        updateSoundLifeTime_(frame, speed);

        while (curSoundIndex_ >= 0 && animation_->getSound(curSoundIndex_)->isNotingOn(frame, true)) {
            startSoundInner_(pos, starter, speed);
        }
    }

    curSoundFrame_ = frame;
}

JAISoundHandle* JAUSoundAnimator::getFreeHandle(const JAUSoundAnimationSound*) {
    return handles_->getFreeHandle();
}

u32 JAUSoundAnimator::getSoundID(const JAUSoundAnimationSound* animationSound,
                                 const JGeometry::TVec3<f32>&, f32) {
    return animationSound->mSoundId;
}

bool JAUSoundAnimator::playsSound(const JAUSoundAnimationSound* animationSound,
                                  const JGeometry::TVec3<f32>&, f32) {
    if (animationSound->playsOnlyOnce()) {
        if (loopCount_ != animationSound->field_0x16) {
            return false;
        }
    } else if (animationSound->playsAtIntervals() &&
               loopCount_ % animationSound->field_0x19 != animationSound->field_0x16)
    {
        return false;
    }

    if (reverse_) {
        if (animationSound->playsOnlyForward()) {
            return false;
        }
    } else if (animationSound->playsOnlyReverse()) {
        return false;
    }

    return true;
}

// volume and pitch grow with the speed of the animation
void JAUSoundAnimator::modifySoundParams(JASSoundParams* params,
                                         const JAUSoundAnimationSound* animationSound, f32 speed) {
    f32 speedUp = speed < 0.0f ? -speed - 1.0f : speed - 1.0f;

    f32 volume = animationSound->field_0x14;
    if ((s8)animationSound->field_0x18 != 0) {
        volume += (s8)animationSound->field_0x18 * 2.0f * speedUp;
    }
    params->mVolume = volume * (1.0f / 127.0f);

    if ((s8)animationSound->field_0x15 != 0) {
        params->mPitch = animationSound->field_0x0c + (s8)animationSound->field_0x15 * speedUp * (1.0f / 32.0f);
    } else {
        params->mPitch = animationSound->field_0x0c;
    }
    params->mPan = animationSound->field_0x17 * (1.0f / 127.0f);
}
