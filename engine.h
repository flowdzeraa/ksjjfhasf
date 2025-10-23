#pragma once

#include "../../cache.h"

namespace SDK {
    namespace Engine {
        namespace Player {
            ULONG64 GetLocalPlayer();
            int IsPlayerVisible(const UINT& index);
            bool IsPlayerValid(const ULONG64& player);
            UINT GetPlayerIndex(const ULONG64& player);
            ULONG64 GetPlayerFromIndex(const int& index);
            Vec3 GetPlayerPosition(const ULONG64& player);
            UCHAR GetPlayerTeamIndex(const ULONG64& player);
            NameEntry GetPlayerNameEntry(const UINT& index);
            ScoreboardEntry GetPlayerScoreboardEntry(const UINT& index);
            std::string GetPlayerNameFromNameEntry(const NameEntry& nameEntry);
        }

        namespace Game {
            bool IsInGame();
            int GetGamePlayerCount();
            Vec2 GetCurrentViewAngles();
            Vec3 GetCurrentCameraPosition();
            Vec2 WorldToScreen(const Vec3& worldPosition);

            std::expected<std::array<Vec2, BONE_IDX_COUNT>, bool> 
                WorldToScreen(const std::array<Vec3, BONE_IDX_COUNT>& worldPositions);

        }

        namespace Bones {
            bool IsBoneValid(const Vec3& bone, const Vec3& origin);
            bool AreBonesValid(const std::array<Vec3, BONE_IDX_COUNT>& bones, const Vec3& origin);
            Vec3 GetBonePosition(const ULONG64& bonePtr, const int& boneId);
            std::array<Vec3, BONE_IDX_COUNT> GetBonePositions(const ULONG64& bonePtr);
        }

        namespace Utils {
            std::optional<ULONG64> FindClosestBoneToCentreScreen(const std::array<Vec2, BONE_IDX_COUNT>& bones);
        }
    }
}