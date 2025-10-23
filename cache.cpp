#include "global.h"

namespace Cache {
	namespace {
		std::mutex playerCacheMutex;

		void CacheLoop() {
			timeBeginPeriod(1);
			std::vector<PlayerData> tempPlayerData;
			tempPlayerData.reserve(100);

			while (true) {
				using namespace SDK;
				if (Engine::Game::IsInGame()) {
					boneBase = decrypt_bone_base();
					clientInfo = decrypt_client_info();
					clientBase = decrypt_client_base(clientInfo);
					DecryptRefDef->ref_def_nn = Kernel::Read<RefDef_T>(DecryptRefDef->GetRefDef());
					
					localPlayer = Engine::Player::GetLocalPlayer();
					if (!Kernel::IsValidPointer(localPlayer)) {
						continue;
					}

					nameArrayPtr = Kernel::Read<ULONG64>(globals::g_baseAddress + Offsets::name_array);
					cameraBasePtr = Kernel::Read<ULONG64>(globals::g_baseAddress + Offsets::camera_base);
					
					const auto localPlayerIndex = Engine::Player::GetPlayerIndex(localPlayer);
					const auto localPlayerTeamIndex = Engine::Player::GetPlayerTeamIndex(localPlayer);

					const auto currentPlayerCount = Engine::Game::GetGamePlayerCount();
					for (int currentPlayerIndex = 0; currentPlayerIndex < currentPlayerCount; ++currentPlayerIndex) {
						if (currentPlayerIndex == localPlayerIndex) {
							continue;
						}

						const auto currentPlayerPtr = Engine::Player::GetPlayerFromIndex(currentPlayerIndex);
						if (!currentPlayerPtr) {
							continue;
						}

						const auto currentPlayerTeamIndex = Engine::Player::GetPlayerTeamIndex(currentPlayerPtr);
						if (currentPlayerTeamIndex == localPlayerTeamIndex) {
							continue;
						}

						const auto currentPlayerValid = Engine::Player::IsPlayerValid(currentPlayerPtr);
						if (!currentPlayerValid) {
							continue;
						}

						const auto playerNameEntry = Engine::Player::GetPlayerNameEntry(currentPlayerIndex);
						const auto playerHealth = playerNameEntry.health;
						if (playerHealth <= 0 || playerHealth > 127) {
							continue;
						}
						
						const auto playerScoreboardEntry = Engine::Player::GetPlayerScoreboardEntry(currentPlayerIndex);
						std::string playerName = Engine::Player::GetPlayerNameFromNameEntry(playerNameEntry);

						// bones
						boneBasePosition = Kernel::Read<Vec3>(clientInfo + Offsets::Bone::bone_base);
						const auto playerBoneIndex = get_bone_index(currentPlayerIndex);
						const auto currentBonePtr = Kernel::Read<ULONG64>(boneBase + (playerBoneIndex * Offsets::Bone::size) + Offsets::Bone::offset);
						if (!Kernel::IsValidPointer(currentBonePtr)) {
							continue;
						}

						const auto isBot = playerScoreboardEntry.isBot;
						const auto kills = playerScoreboardEntry.kills;
						const auto deaths = playerScoreboardEntry.deaths;
						const auto status = playerScoreboardEntry.status;

						localPlayerPosition = Engine::Player::GetPlayerPosition(localPlayer);
						const auto isPlayerVisible = Engine::Player::IsPlayerVisible(currentPlayerIndex);

						float distance = localPlayerPosition.Distance(Engine::Player::GetPlayerPosition(currentPlayerPtr)) / 40.f;

						tempPlayerData.emplace_back(
							currentPlayerIndex,
							currentPlayerPtr,
							currentBonePtr,
							playerHealth,
							playerName,
							kills,
							deaths,
							status,
							isBot,
							isPlayerVisible,
							distance
						);
					}

					{
						std::lock_guard<std::mutex> lock(playerCacheMutex);
						std::swap(playerData, tempPlayerData);
					}

					tempPlayerData.clear();
				}

				std::this_thread::sleep_for(std::chrono::milliseconds(1));
				//std::this_thread::yield();
			}
		
			timeEndPeriod(1);
		}
	}

	void Start() {
		auto thread = std::thread(CacheLoop);
		auto threadHandle = thread.native_handle();
		SetThreadPriority(threadHandle, THREAD_PRIORITY_HIGHEST);
		thread.detach();
	}

	void Stop() {
	}
}