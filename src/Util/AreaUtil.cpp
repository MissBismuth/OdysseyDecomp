#include "Util/AreaUtil.h"

#include "Area/ExtForceArea.h"
#include "Area/ForceRecoveryKidsArea.h"
#include "Area/MoveArea2D.h"
#include "Library/Area/AreaObjUtil.h"
#include "Library/LiveActor/ActorFlagFunction.h"
#include "Library/LiveActor/ActorPoseUtil.h"
#include "Library/LiveActor/LiveActor.h"
#include "Library/Math/MathUtil.h"
#include "PlayerUtil.h"
#include "nn/types.h"

namespace rs {
al::AreaObj* tryFind2DAreaObj(const al::IUseAreaObj* user, const sead::Vector3f& position) {
    return al::tryFindAreaObj(user, "2DMoveArea", position);
}

MoveArea2D* tryFind2DAreaObj(const al::LiveActor* actor, sead::Vector3f* f1, sead::Vector3f* f2) {
    // TODO: fix
    sead::Vector3f position = al::getTrans(actor);
    MoveArea2D* hereArea = dynamic_cast<MoveArea2D*>(tryFind2DAreaObj(actor, position));
    if (hereArea == nullptr)
        return nullptr;
    if (f1 != nullptr) {
        position = al::getTrans(actor);
        calc2DAreaLockDir(f1, hereArea, position);
    }
    if (f2 != nullptr)
        get2DAreaPos(f2, hereArea);
    return hereArea;
}

void calc2DAreaLockDir(sead::Vector3f* lockDir, const al::AreaObj* area,
                       const sead::Vector3f& trans) {
    // TODO: check casts
    float temp = 0.0;
    ((MoveArea2D*)area)
        ->calcSnapPower(lockDir, &temp, trans, ((MoveArea2D*)area)->getSurfaceDistance());
}

void get2DAreaPos(sead::Vector3f* pos, const al::AreaObj* area) {
    sead::Matrix34f mtx = al::getAreaObjBaseMtx(area);
    sead::Vector3f vec = mtx.getBase(3);
    // TODO: wtf is this???
    // pos->operator=(mtx.getBase(3));
    // pos->set(mtx.x, mtx.y, mtx.z);
    // pos->x = mtx.getBase(3).x;
    // asm volatile("" ::: "memory");
    // pos->y = mtx.getBase(3).y;
    // asm volatile("" ::: "memory");
    // pos->z = mtx.getBase(3).z;

    volatile f32* x = &pos->x;
    *x = mtx.getBase(3).x;
    volatile f32* y = &pos->y;
    *y = mtx.getBase(3).y;
    volatile f32* z = &pos->z;
    *z = mtx.getBase(3).z;
}

bool isIn2DArea(const al::LiveActor* actor, sead::Vector3f* f1, sead::Vector3f* f2) {
    sead::Vector3f actorTrans = al::getTrans(actor);
    al::AreaObj* area = tryFind2DAreaObj(actor, actorTrans);
    if (area) {
        if (f1)
            calc2DAreaLockDir(f1, area, actorTrans);
        if (f2)
            get2DAreaPos(f2, area);
        return true;
    }
    return false;
}

bool isInChangeStage(const al::LiveActor* actor, const sead::Vector3f* trans);

bool isInWarpArea(const al::LiveActor* actor) {
    if (!al::isAreaTarget(actor))
        return false;
    al::AreaObj* area = al::tryFindAreaObj(actor, "WarpArea", al::getTrans(actor));
    if (!area)
        return false;
    s32 something = 0;
    if (al::tryGetAreaObjArg(&something, area, "HackActorTypeDefaultNoCheck"))
        return isPlayerHackType(actor, something);
    return true;
}

bool isInLowGravityArea(const al::LiveActor* actor) {
    return al::isInAreaObj(actor, "LowGravityArea", al::getTrans(actor));
}

bool isInItemVanishArea(const al::LiveActor* actor) {
    return al::isInAreaObj(actor, "ItemVanishArea", al::getTrans(actor));
}

bool tryFindStageMapAreaAndGetPlayerPoint(sead::Vector3f* playerPoint, const al::IUseAreaObj* user,
                                          const sead::Vector3f& trans);
bool calcFindWaterAreaSurfaceNoWaveByArrow(const al::LiveActor* actor, sead::Vector3f*,
                                           sead::Vector3f*, const sead::Vector3f&,
                                           const sead::Vector3f&);

bool isPushOut2DAreaOpposite(const al::AreaObj* area) {
    s32 pushOutDir = false;
    al::tryGetAreaObjArg(&pushOutDir, area, "PushOutDir");
    return pushOutDir == 1;
}

bool isFaceTo2DAreaPushOutDir(const al::AreaObj* area) {
    bool isFaceToPushOutDir = false;
    al::tryGetAreaObjArg(&isFaceToPushOutDir, area, "IsFaceToPushOutDir");
    return isFaceToPushOutDir;
}

void calc2DAreaFreeDir(sead::Vector3f* freeDir, const al::AreaObj* area,
                       const sead::Vector3f& trans) {
    // TODO: fix
    sead::Vector3f gravity(0, 0, 0);
    if (calc2DAreaGravity(&gravity, area, trans)) {
        sead::Vector3f snapPowerVec(0, 0, 0);
        f32 snapPower = 0.0f;
        calc2DAreaSnapPower(&snapPowerVec, &snapPower, area, trans);
        *freeDir = snapPowerVec.cross(gravity);
        al::normalize(freeDir);
    }
}

bool calc2DAreaGravity(sead::Vector3f* gravity, const al::AreaObj* area,
                       const sead::Vector3f& trans) {
    f32 f = 0.0f;
    return dynamic_cast<const MoveArea2D*>(area)->calcGravityDir(gravity, &f, trans);
}

bool calc2DAreaSnapPower(sead::Vector3f* f1, f32* snapPower, const al::AreaObj* area,
                         const sead::Vector3f& trans) {
    const MoveArea2D* moveArea = dynamic_cast<const MoveArea2D*>(area);
    return moveArea->calcSnapPower(f1, snapPower, trans, moveArea->getSurfaceDistance());
}

bool calc2DAreaDistanceGravity(sead::Vector3f* gravity, const al::AreaObj* area,
                               const sead::Vector3f& trans) {
    // TODO: fix
    MoveArea2D* moveArea = ((MoveArea2D*)area);
    f32 f = 0.0f;
    if (((MoveArea2D*)area)->calcGravityDir(gravity, &f, trans)) {
        f32 fVar3 = f - moveArea->getGravityOffset();
        if (fVar3 <= 1.0f)
            fVar3 = 1.0f;
        // f = f * (4e6f / ( fVar3 * fVar3));
        *gravity = *gravity * f * (4e6f / (fVar3 * fVar3));
        return true;
    }
    return false;
}

f32 get2DAreaSurfaceDistance(const al::AreaObj* area) {
    return ((MoveArea2D*)area)->getSurfaceDistance();
}

bool calc2DAreaSnapPowerSurfaceDistance(sead::Vector3f* s, f32* snapPower, const al::AreaObj* area,
                                        const sead::Vector3f& trans, f32 surfaceDistance) {
    return ((MoveArea2D*)area)->calcSnapPower(s, snapPower, trans, surfaceDistance);
}

ExtForceArea* calcExtForceAreaVelocity(sead::Vector3f* actorVelocity, const al::IUseAreaObj* user,
                                       const sead::Vector3f& trans, const sead::Vector3f& vec2,
                                       const sead::Vector3f& velocity) {
    ExtForceArea* retValue =
        dynamic_cast<ExtForceArea*>(al::tryFindAreaObj(user, "ExtForceArea", trans));
    if (retValue == nullptr) {
        return nullptr;
        // retValue = (ExtForceArea *)0x1;
    }
    retValue->calcExtForce(actorVelocity, trans, vec2, velocity);
    return retValue;
}

bool tryFindRecoveryTargetPosArea(bool* isNoCollideGround, sead::Vector3f* targetPos,
                                  sead::Vector3f* targetRotate, const al::AreaObj** area,
                                  const al::IUseAreaObj* user, const sead::Vector3f& trans) {
    ForceRecoveryKidsArea* recoveryArea;
    sead::Vector3f uVar2;

    recoveryArea = dynamic_cast<ForceRecoveryKidsArea*>(
        al::tryFindAreaObj(user, "RecoveryTargetPosKidsArea", trans));
    if (recoveryArea != nullptr) {
        *isNoCollideGround = false;
        al::tryGetAreaObjArg(isNoCollideGround, recoveryArea, "IsNoCollideGround");
        targetPos->set(recoveryArea->getTargetPos());
        targetRotate->set(recoveryArea->getTargetUp());
        // targetPos->z = recoveryArea->getTargetPos().z;
        // uVar2 = recoveryArea->getTargetPos();
        // targetPos->x = uVar2.x;
        // targetPos->y = (float)(int)((ulong)uVar2.x >> 0x20);
        // targetRotate->z = recoveryArea->getTargetUp().z;
        // uVar2 = recoveryArea->getTargetUp();
        // targetRotate->x = uVar2.x;
        // targetRotate->y = (float)(int)((ulong)uVar2.x >> 0x20);
        //*area = pAVar1;
    }
    return recoveryArea != nullptr;
}

bool tryFindForceRecoveryArea(sead::Vector3f* targetPos, sead::Vector3f* targetRotate,
                              const al::AreaObj** area, const al::IUseAreaObj* user,
                              const sead::Vector3f& trans) {
    ForceRecoveryKidsArea* recoveryArea = dynamic_cast<ForceRecoveryKidsArea*>(
        al::tryFindAreaObj(user, "ForceRecoveryKidsArea", trans));
    // todo tf is happening here
    if (recoveryArea) {
        targetPos->z = recoveryArea->getTargetPos().z;
        float uVar2 = recoveryArea->getTargetPos().x;
        targetPos->x = uVar2;
        targetPos->y = (ulong)uVar2 >> 0x20;
        targetRotate->z = recoveryArea->getTargetUp().z;
        uVar2 = recoveryArea->getTargetUp().x;
        targetRotate->x = uVar2;
        targetRotate->y = (ulong)uVar2 >> 0x20;
        *area = recoveryArea;
    }
    return recoveryArea;
}

bool isInTriangleDisk(const al::Triangle& triangle, const sead::Vector3<float>& vec1,
                      const sead::Vector3<float>& vec2, float f1, float f2) {
    sead::Vector3f pfVar1;
    sead::Vector3f pfVar2;
    float fVar4;
    float fVar5;
    float fVar6;
    float fVar7;
    float fVar8;
    float fVar9;
    float fVar10;
    float fVar11;
    float fVar12;
    float fVar13;
    float fVar14;
    float fVar15;
    float fVar16;

    pfVar1 = triangle.getFaceNormal();
    fVar8 = vec1.x;
    fVar10 = vec1.y;
    fVar6 = vec2.y * f1;
    fVar13 = vec1.z;
    fVar4 = vec2.x * f1;
    fVar12 = vec2.z * f1;
    fVar15 = fVar10 - fVar6;
    fVar14 = fVar8 - fVar4;
    fVar16 = fVar13 - fVar12;
    pfVar2 = triangle.getPos(0);
    fVar5 = pfVar1.x;
    fVar7 = pfVar1.y;
    fVar9 = pfVar1.z;
    fVar11 =
        (fVar14 - pfVar2.x) * fVar5 + (fVar15 - pfVar2.y) * fVar7 + (fVar16 - pfVar2.z) * fVar9;
    if (fVar11 * (((fVar4 + fVar8) - pfVar2.x) * fVar5 + ((fVar6 + fVar10) - pfVar2.y) * fVar7 +
                  ((fVar12 + fVar13) - pfVar2.z) * fVar9) >
        0.0) {
        return false;
    }
    fVar4 = f1 + f1;
    fVar6 = fVar4 * vec2.x + 0.0f;
    fVar8 = fVar4 * vec2.y + 0.0f;
    fVar4 = fVar4 * vec2.z + 0.0f;
    fVar11 = fVar11 / (fVar5 * fVar6 + fVar7 * fVar8 + fVar9 * fVar4);
    fVar14 = fVar14 - fVar6 * fVar11;
    fVar15 = fVar15 - fVar8 * fVar11;
    fVar16 = fVar16 - fVar4 * fVar11;
    pfVar1 = triangle.getPos(0);
    fVar6 = pfVar1.y - fVar15;
    fVar11 = pfVar1.x - fVar14;
    fVar5 = pfVar1.z - fVar16;
    pfVar1 = triangle.getEdgeNormal(0);
    fVar4 = -f2;
    if (fVar4 > pfVar1.z * fVar5 + pfVar1.x * fVar11 + pfVar1.y * fVar6)
        return false;
    pfVar1 = triangle.getEdgeNormal(1);
    if (fVar4 > fVar11 * pfVar1.x + fVar6 * pfVar1.y + fVar5 * pfVar1.z)
        return false;
    pfVar1 = triangle.getEdgeNormal(2);
    if (fVar11 * pfVar1.x + fVar6 * pfVar1.y + fVar5 * pfVar1.z > f2)
        return false;
    pfVar1 = triangle.getEdgeNormal(1);
    fVar6 = pfVar1.y - fVar15;
    fVar11 = pfVar1.x - fVar14;
    fVar5 = pfVar1.z - fVar16;
    pfVar1 = triangle.getEdgeNormal(1);
    if (fVar4 > fVar11 * pfVar1.x + fVar6 * pfVar1.y + fVar5 * pfVar1.z)
        return false;
    pfVar1 = triangle.getEdgeNormal(2);
    if (fVar4 > fVar11 * pfVar1.x + fVar6 * pfVar1.y + fVar5 * pfVar1.z)
        return false;
    pfVar1 = triangle.getEdgeNormal(0);
    if (fVar11 * pfVar1.x + fVar6 * pfVar1.y + fVar5 * pfVar1.z > f2)
        return false;
    pfVar1 = triangle.getEdgeNormal(2);
    fVar15 = pfVar1.y - fVar15;
    fVar14 = pfVar1.x - fVar14;
    fVar16 = pfVar1.z - fVar16;
    pfVar1 = triangle.getEdgeNormal(2);
    if (fVar4 > fVar14 * pfVar1.x + fVar15 * pfVar1.y + fVar16 * pfVar1.z)
        return false;
    pfVar1 = triangle.getEdgeNormal(0);
    if (fVar4 > fVar14 * pfVar1.x + fVar15 * pfVar1.y + fVar16 * pfVar1.z)
        return false;
    pfVar1 = triangle.getEdgeNormal(1);
    if (fVar14 * pfVar1.x + fVar15 * pfVar1.y + fVar16 * pfVar1.z <= f2)
        return true;
    return false;
}

}  // namespace rs
