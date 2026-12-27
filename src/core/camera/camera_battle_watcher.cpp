#include "core/camera/camera_battle_watcher.h"
#include "core/system/video_mode.h"
#include "core/camera/shot_car.h"
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include <new>

static const int kApproachHoldFrames = 2 * VideoFrameRate;
static const int kBattleHoldFrames = 4 * VideoFrameRate;

float calcCarDistanceSq(const RaceCarList *carList, int carA, int carB) {
    const MapCar *pa = (const MapCar *)carList->cars[carA]->physics;
    const MapCar *pb = (const MapCar *)carList->cars[carB]->physics;
    float dx = pa->positionX(0.0f) - pb->positionX(0.0f);
    float dy = pa->positionY(0.0f) - pb->positionY(0.0f);
    float dz = pa->positionZ(0.0f) - pb->positionZ(0.0f);
    return dx * dx + dy * dy + dz * dz;
}

int evalCarRelation(const RaceCarList *carList, const CameraCarRelationTable *relations, int carA, int carB) {
    float distSq = calcCarDistanceSq(carList, carA, carB);
    int rel = 0;
    if (distSq < 100.0f) {
        rel = 1;
    }
    int tableRel = relations->relation[carA][carB];
    switch (tableRel) {
        case 1:
        case 2:
        case 3:
            rel = tableRel;
            break;
    }
    return rel;
}

void CameraBattleSlot::reset() {
    changed = 0;
    prevTargetCar = -1;
    sinceChangeFrames = 0;
    stateFrames = 0;
    prevState = 0;
    state = 0;
    active = 0;
    targetCar = -1;
}

void CameraBattleSlot::savePrev() {
    prevTargetCar = targetCar;
    prevState = state;
    sinceChangeFrames = 0;
}

void CameraBattleSlot::tickSinceChange() {
    sinceChangeFrames++;
    if (sinceChangeFrames > 30000) {
        sinceChangeFrames = 30000;
    }
}

void CameraBattleSlot::setIdle() {
    active = 0;
    stateFrames = 0;
    state = 0;
    targetCar = -1;
}

void CameraBattleSlot::setApproaching(int car) {
    active = 0;
    stateFrames = 0;
    targetCar = car;
    state = 1;
}

void CameraBattleSlot::setBattling(int car) {
    targetCar = car;
    state = 2;
    stateFrames = 0;
    active = 1;
}

void CameraBattleSlot::setFollowing(int car) {
    targetCar = car;
    state = 3;
    stateFrames = 0;
    active = 1;
}

int CameraBattleSlot::getActiveTarget() const {
    int res = -1;
    if (active != 0) {
        res = targetCar;
    }
    return res;
}

void CameraBattleWatcher::reset() {
    for (int i = 6; i >= 0; --i) {
        slots[i].reset();
        cooldown[i] = 40;
        rankToCar[i] = -1;
        prevRankToCar[i] = -1;
        carToRank[i] = -1;
        prevCarToRank[i] = -1;
    }
}

int CameraBattleWatcher::findBestRival(
    const RaceCarList *carList,
    int carIdx,
    int minForwardRel,
    int minBackwardRel
) const {
    int best = -1;
    int bestRank = 7;
    int count = carList->count;
    int rank;
    for (int i = 0; i < count; ++i) {
        if (pairMatrix[carIdx][i] >= minForwardRel) {
            rank = carToRank[i];
            if (rank < bestRank && calcCarDistanceSq(carList, carIdx, i) < 400.0f) {
                best = i;
                bestRank = rank;
            }
        }
    }
    if (best < 0) {
        bestRank = -1;
        int bestRel = 0;
        for (int i = 0; i < count; ++i) {
            int rel = pairMatrix[i][carIdx];
            if (rel >= minBackwardRel) {
                rank = carToRank[i];
                if (rank > bestRank && rel >= bestRel && calcCarDistanceSq(carList, carIdx, i) < 400.0f) {
                    best = i;
                    bestRank = rank;
                    bestRel = rel;
                }
            }
        }
    }
    return best;
}

void CameraBattleWatcher::update(
    const RaceBattleContext *raceCtx,
    const CameraBattleDirector *director,
    int locked
) {
    const RaceCarList *carList = raceCtx->carList;
    const CameraCarRelationTable *relations = &director->relations;
    int count = carList->count;
    int i;

    for (i = 6; i >= 0; --i) {
        CameraBattleSlot *slot = &slots[i];
        slot->tickSinceChange();
        slot->changed = 0;
    }

    // Rebuild the pairwise battle-relation matrix for all active cars.
    for (i = 0; i < count; ++i) {
        for (int j = 0; j < count; ++j) {
            int val;
            if (i == j) {
                val = -1;
            } else {
                switch (evalCarRelation(carList, relations, i, j)) {
                    case 1:
                        val = 1;
                        break;
                    case 2:
                        val = 2;
                        break;
                    case 3:
                        val = 3;
                        break;
                    default:
                        val = 0;
                        break;
                }
            }
            pairMatrix[i][j] = val;
        }
    }

    for (i = 0; i < 7; ++i) {
        prevRankToCar[i] = rankToCar[i];
        prevCarToRank[i] = carToRank[i];
        rankToCar[i] = -1;
        carToRank[i] = -1;
    }

    // Populate current 0-based race rankings alongside the previous frame's order.
    for (i = 0; i < count; ++i) {
        int r = raceCtx->carList->cars[i]->physics->rank - 1;
        rankToCar[r] = i;
        carToRank[i] = r;
    }

    // Advance each car's battle slot: approach (1), battle (2), follow (3), or idle (0).
    for (int car = 0; car < count; ++car) {
        CameraBattleSlot *slot = &slots[car];
        int target = slot->targetCar;
        int onCooldown = 0;
        if (cooldown[car] > 0) {
            cooldown[car]--;
            onCooldown = 1;
        }
        int cand;
        if (target >= 0) {
            if (onCooldown) {
                continue;
            }
            cand = findBestRival(carList, car, 2, 1);
            int rel = evalCarRelation(carList, relations, car, target);
            if (rel == 0) {
                rel = evalCarRelation(carList, relations, target, car);
            }
            switch (slot->state) {
                case 1:
                    if (locked) {
                        slot->savePrev();
                        slot->setIdle();
                        slot->changed = 1;
                    } else if (cand >= 0 && target != cand) {
                        slot->savePrev();
                        slot->setBattling(cand);
                        slot->changed = 1;
                    } else {
                        switch (rel) {
                            case 1:
                                slot->stateFrames++;
                                if (slot->stateFrames > kApproachHoldFrames) {
                                    slot->savePrev();
                                    slot->setFollowing(target);
                                    slot->changed = 1;
                                }
                                break;
                            case 2:
                            case 3:
                                slot->savePrev();
                                slot->setBattling(target);
                                slot->changed = 1;
                                break;
                            default:
                                slot->savePrev();
                                slot->setIdle();
                                slot->changed = 1;
                                break;
                        }
                    }
                    break;
                case 2:
                    // Drop battle lock once the rival separates past 30 m (900 m^2).
                    if (calcCarDistanceSq(carList, car, target) > 900.0f) {
                        slot->savePrev();
                        slot->setIdle();
                        slot->changed = 1;
                    } else if (slot->stateFrames < kBattleHoldFrames) {
                        slot->stateFrames++;
                    } else if (rel != 2 && rel != 3) {
                        slot->savePrev();
                        slot->setFollowing(target);
                    }
                    break;
                case 3:
                    if (calcCarDistanceSq(carList, car, target) > 900.0f) {
                        slot->savePrev();
                        slot->setIdle();
                        slot->changed = 1;
                    } else if (!locked) {
                        if (cand >= 0 && target != cand) {
                            slot->savePrev();
                            slot->setBattling(cand);
                            slot->changed = 1;
                        } else {
                            slot->stateFrames++;
                            if (slot->stateFrames > kBattleHoldFrames) {
                                slot->savePrev();
                                slot->setIdle();
                                slot->changed = 1;
                            } else if (rel == 2 || rel == 3) {
                                slot->savePrev();
                                slot->setBattling(target);
                            }
                        }
                    }
                    break;
                default:
                    slot->setIdle();
                    break;
            }
        } else {
            // Acquire a new approaching rival once the idle hold window expires.
            if (onCooldown) {
                continue;
            }
            if (slot->stateFrames < kBattleHoldFrames) {
                slot->stateFrames++;
            } else if (!locked) {
                cand = findBestRival(carList, car, 1, 1);
                if (cand >= 0) {
                    slot->savePrev();
                    slot->setApproaching(cand);
                }
            }
        }
    }
}
