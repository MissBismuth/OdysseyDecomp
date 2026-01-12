#pragma once

#include <math/seadVector.h>

#include "Library/Area/AreaObj.h"

class ForceRecoveryKidsArea : public al::AreaObj {
public:
    ForceRecoveryKidsArea(const char* name);

    void init(const al::AreaInitInfo& info) override;

    sead::Vector3f getTargetPos() {return mTargetPos;}
    sead::Vector3f getTargetUp() {return mTargetUp;}
private:
    sead::Vector3f mTargetPos;
    sead::Vector3f mTargetUp;
};
