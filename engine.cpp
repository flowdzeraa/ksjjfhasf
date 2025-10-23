#include "global.h"

namespace SDK {
	namespace Engine {
		namespace Player {
            ULONG64 GetLocalPlayer() {
                if (Kernel::IsValidPointer(Cache::clientInfo)) {
                    const auto localIndexBase = Kernel::Read<ULONG64>(Cache::clientInfo + Offsets::local_index);
                    if (Kernel::IsValidPointer(localIndexBase)) {
                        auto localIndex = Kernel::Read<int>(localIndexBase + Offsets::local_index_pos);
                        return GetPlayerFromIndex(localIndex);
                    }
                }

                return 0;
            }

            int IsPlayerVisible(const UINT& index) {
                auto sightedEnemyFools = Kernel::Read<ClientBits>(Cache::clientInfo + Offsets::o_visible_bit);
                const auto bitmask = 0x80000000 >> (index & 0x1F);
                return sightedEnemyFools.array[index >> 5] & bitmask;
            }

            bool IsPlayerValid(const ULONG64& player) {
                return Kernel::Read<bool>(player + Offsets::Player::valid);
            }
            
            UINT GetPlayerIndex(const ULONG64& player) {
                if (!Kernel::IsValidPointer(Cache::clientInfo)) {
                    return 0;
                }

                return (player - Cache::clientInfo) / Offsets::Player::size;
            }
            
            ULONG64 GetPlayerFromIndex(const int& index) {
                if (Kernel::IsValidPointer(Cache::clientInfo)) {
                    if (Kernel::IsValidPointer(Cache::clientBase)) {
                        return Cache::clientBase + (index * Offsets::Player::size);
                    }
                }

                return 0;
            }

            Vec3 GetPlayerPosition(const ULONG64& player) {
                const auto playerPositionPtr = Kernel::Read<ULONG64>(player + Offsets::Player::pos);
                if (!Kernel::IsValidPointer(playerPositionPtr)) {
                    return Vec3();
                }

                return Kernel::Read<Vec3>(playerPositionPtr + 0x70);
            }

            UCHAR GetPlayerTeamIndex(const ULONG64& player) {
                return Kernel::Read<UCHAR>(player + Offsets::Player::team);
            }

            NameEntry GetPlayerNameEntry(const UINT& index) {
                NameEntry playerNameEntry { };

                if (!Kernel::IsValidPointer(Cache::nameArrayPtr)) {
                    return playerNameEntry;
                }
                
                playerNameEntry = Kernel::Read<NameEntry>(Cache::nameArrayPtr + Offsets::name_array_pos + (index * Offsets::name_array_size));
                return playerNameEntry;
            }

            ScoreboardEntry GetPlayerScoreboardEntry(const UINT& index) {
                if (!Kernel::IsValidPointer(Cache::clientInfo)) {
                    return ScoreboardEntry();
                }

                return Kernel::Read<ScoreboardEntry>(Cache::clientInfo + Offsets::scoreboard + (index * Offsets::scoreboardsize));
            }

            std::string GetPlayerNameFromNameEntry(const NameEntry& nameEntry) {
                if (!nameEntry.name) {
                    return "Unknown Player";
                }

                const size_t nameLength = strnlen(nameEntry.name, sizeof(nameEntry.name));
                if (nameLength == 0) {
                    return "Unknown Player";
                }

                for (size_t i = 0; i < nameLength; ++i) {
                    const unsigned char uc = static_cast<unsigned char>(nameEntry.name[i]);
                    const bool isValidChar = isprint(uc) && uc != '\t' && uc != '\n' && uc != '\r';

                    if (!isValidChar) {
                        return "Player";
                    }
                }

                return std::string(nameEntry.name, nameLength);
            }
		} // namespace Player

		namespace Game {
            bool IsInGame() {
                return (bool)((Kernel::Read<int>(globals::g_baseAddress + Offsets::game_mode)) > 1);
            }

            int GetGamePlayerCount() {
                return Kernel::Read<int>(globals::g_baseAddress + Offsets::game_mode);
            }

            Vec2 GetCurrentViewAngles() {
                if (!Kernel::IsValidPointer(Cache::cameraBasePtr)) {
                    return Vec2();
                }

                return Kernel::Read<Vec2>(Cache::cameraBasePtr + Offsets::camera_pos + 0xC);
            }
            
            Vec3 GetCurrentCameraPosition() {
                if (!Kernel::IsValidPointer(Cache::cameraBasePtr)) {
                    return Vec3();
                }

                return Kernel::Read<Vec3>(Cache::cameraBasePtr + Offsets::camera_pos);
            }

            Vec2 WorldToScreen(const Vec3& worldPosition) {
                const auto& refDef = DecryptRefDef->ref_def_nn;
                const auto& cameraPosition = Cache::cameraPosition;

                const auto screenWidth = static_cast<float>(Render::g_screenWidth);
                const auto screenHeight = static_cast<float>(Render::g_screenHeight);
                const auto halfScreenWidth = static_cast<float>(Render::g_halfScreenWidth);
                const auto halfScreenHeight = static_cast<float>(Render::g_halfScreenHeight);
                
                const auto local = worldPosition - cameraPosition;
                const auto transform = Vec3(
                    local.Dot(refDef.axis[ RIGHT_VEC ]),
                    local.Dot(refDef.axis[   UP_VEC  ]),
                    local.Dot(refDef.axis[FORWARD_VEC])
                );

                if (transform.Z < 0.01f) { // is behind our player?
                    return Vec2();
                }

                const auto Zreciprocal = 1.0f / transform.Z;
                
                Vec2 screenPosition;
                screenPosition.X = halfScreenWidth * (1.0f - (transform.X / refDef.fov.X * Zreciprocal));
                screenPosition.Y = halfScreenHeight * (1.0f - (transform.Y / refDef.fov.Y * Zreciprocal));

                // out of bounds check
                //if (screenPosition.X < 1 || screenPosition.Y < 1 || screenPosition.X > screenWidth ||  screenPosition.Y > screenHeight){
                //    return Vec2();
                //}

                return screenPosition;
            }

            std::expected<std::array<Vec2, BONE_IDX_COUNT>, bool> WorldToScreen(const std::array<Vec3, BONE_IDX_COUNT>& worldPositions) {
                std::array<Vec2, BONE_IDX_COUNT> screenPositions { };

                const auto& refDef = DecryptRefDef->ref_def_nn;
                const auto& cameraPosition = Cache::cameraPosition;

                const auto screenWidth = static_cast<float>(Render::g_screenWidth);
                const auto screenHeight = static_cast<float>(Render::g_screenHeight);
                const auto halfScreenWidth = static_cast<float>(Render::g_halfScreenWidth);
                const auto halfScreenHeight = static_cast<float>(Render::g_halfScreenHeight);
                
                SIZE_T i = 0ull;
                for (const auto& worldPosition : worldPositions) {
                    const auto local = worldPosition - cameraPosition;
                    const auto transform = Vec3(
                        local.Dot(refDef.axis[ RIGHT_VEC ]),
                        local.Dot(refDef.axis[   UP_VEC  ]),
                        local.Dot(refDef.axis[FORWARD_VEC])
                    );

                    if (transform.Z < 0.01f) { // is behind our player?
                        return std::unexpected(false);
                    }

                    const auto Zreciprocal = 1.0f / transform.Z;

                    screenPositions[i] = {
                        halfScreenWidth* (1.0f - (transform.X / refDef.fov.X * Zreciprocal)),
                        halfScreenHeight* (1.0f - (transform.Y / refDef.fov.Y * Zreciprocal))
                    };

                    // out of bounds check
                    //if (screenPositions[i].X < 1 || screenPositions[i].Y < 1 || screenPositions[i].X > screenWidth || screenPositions[i].Y > screenHeight) {
                    //    return std::unexpected(false);
                    //}
                    
                    i++;
                }

                return screenPositions;
            }
		} // namespace Game

		namespace Bones {
            bool IsBoneValid(const Vec3& bone, const Vec3& origin) {
                return origin.DistanceTo(bone) <= 500;
            }

            static bool ValidateBoneChain(
                const std::array<Vec3, BONE_IDX_COUNT>& bones, 
                std::initializer_list<int> chainIndices, 
                const Vec3& origin) {
                std::vector<int> indices(chainIndices);
                
                for (ULONG64 i = 0; i < indices.size() - 1; ++i) {
                    const auto& bone1 = bones[indices[i]];
                    const auto& bone2 = bones[indices[i + 1]];

                    if (bone1.DistanceTo(bone2) >= 40 && origin.DistanceTo(bone1) >= 500) {
                        return false;
                    }
                }

                return true;
            }

            bool AreBonesValid(const std::array<Vec3, BONE_IDX_COUNT>& bones, const Vec3& origin) {
                if (bones.empty()) {
                    return false;
                }

                if (!ValidateBoneChain(bones, { 0, 1, 2, 3, 4, 5 }, origin))
                    return false;

                if (!ValidateBoneChain(bones, { 5, 14, 15, 16, 17 }, origin))
                    return false;

                if (!ValidateBoneChain(bones, { 5, 6, 7, 8, 9 }, origin))
                    return false;

                if (!ValidateBoneChain(bones, { 3, 10, 11, 12, 13 }, origin))
                    return false;

                return true;
            }

            // TODO, try read whole bone at once, iterate that memory for bones we want.
            Vec3 GetBonePosition(const ULONG64& bonePtr, const int& boneId) {
                if (!Kernel::IsValidPointer(Cache::boneBase) || !Kernel::IsValidPointer(Cache::clientInfo)) {
                    return Vec3();
                }

                auto bonePosition = Kernel::Read<Vec3>(bonePtr + (boneId * 0x20) + 0x10);
                if (!bonePosition) {
                    return Vec3();
                }

                bonePosition += Cache::boneBasePosition;
                return bonePosition;
            }

            constexpr int maxBoneId = BONE_POS_RIGHT_FOOT_4;
            constexpr ULONG64 boneDataReadSize = (maxBoneId + 1) * 0x20;
            std::array<Vec3, BONE_IDX_COUNT> GetBonePositions(const ULONG64& bonePtr) {
                std::array<Vec3, BONE_IDX_COUNT> bonePositions { };
                if (!Kernel::IsValidPointer(Cache::boneBase) || !Kernel::IsValidPointer(Cache::clientInfo)) {
                    return bonePositions;
                }

                constexpr int maxBoneId = BONE_POS_RIGHT_FOOT_4;

                std::array<char, boneDataReadSize> boneDataBuffer { };
                Kernel::ReadMemory(bonePtr, boneDataBuffer.data(), boneDataBuffer.size());

                constexpr std::array<int, BONE_IDX_COUNT> desiredBoneIds = {
                    BONE_POS_HEAD, BONE_POS_NECK, BONE_POS_CHEST, BONE_POS_MID, BONE_POS_TUMMY, BONE_POS_PELVIS, 
                    
                    BONE_POS_LEFT_FOOT_1, BONE_POS_LEFT_FOOT_2, BONE_POS_LEFT_FOOT_3, BONE_POS_LEFT_FOOT_4, 
                    BONE_POS_LEFT_HAND_1, BONE_POS_LEFT_HAND_2, BONE_POS_LEFT_HAND_3, BONE_POS_LEFT_HAND_4, 
                    
                    BONE_POS_RIGHT_FOOT_1, BONE_POS_RIGHT_FOOT_2, BONE_POS_RIGHT_FOOT_3, BONE_POS_RIGHT_FOOT_4, 
                    BONE_POS_RIGHT_HAND_1, BONE_POS_RIGHT_HAND_2, BONE_POS_RIGHT_HAND_3, BONE_POS_RIGHT_HAND_4
                };

                for (ULONG64 i = 0; i < BONE_IDX_COUNT; ++i) {
                    const int boneId = desiredBoneIds[i];
                    const auto offset = static_cast<ULONG64>(boneId) * 0x20 + 0x10;
                    auto& bonePosition = *reinterpret_cast<Vec3*>(boneDataBuffer.data() + offset);

                    bonePosition += Cache::boneBasePosition;
                    bonePositions[i] = bonePosition;
                }

                return bonePositions;
            }
		} // namespace Bones

        namespace Utils {
            std::optional<ULONG64> FindClosestBoneToCentreScreen(const std::array<Vec2, BONE_IDX_COUNT>& bones) {
                const auto screenCentre = Vec2(
                    static_cast<float>(Render::g_halfScreenWidth),
                    static_cast<float>(Render::g_halfScreenHeight)
                );

                float minDistanceSqrd = FLT_MAX;
                std::optional<ULONG64> closestBoneIdx = std::nullopt;

                for (ULONG64 i = 0; i < bones.size(); ++i) {
                    const auto& bonePosition = bones[i];

                    float dx = bonePosition.X - screenCentre.X;
                    float dy = bonePosition.Y - screenCentre.Y;
                    float distanceSqrd = (dx * dx) + (dy * dy);

                    if (distanceSqrd < minDistanceSqrd) {
                        minDistanceSqrd = distanceSqrd;
                        closestBoneIdx = i;
                    }
                }

                return closestBoneIdx;
            }
        } // namespace Utils
	}
}


