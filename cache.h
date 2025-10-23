#pragma once

struct PlayerData {
	int playerIndex;
	ULONG64 player;
	ULONG64 bonePtr;
	// bone positions
	//std::array<SDK::Vec3, SDK::BONE_IDX_COUNT> playerBones;

	// data from NameEntry
	int playerHealth;
	std::string playerName;

	// data from ScoreboardEntry
	int kills;
	int deaths;
	int sbStatus;
	int isBot;

	// other
	bool isVisible;
	float distance;
};


namespace Cache {
	inline ULONG64 boneBase = 0;
	inline ULONG64 clientInfo = 0;
	inline ULONG64 clientBase = 0;
	inline ULONG64 localPlayer = 0;
	inline ULONG64 nameArrayPtr = 0;
	inline ULONG64 cameraBasePtr = 0;

	inline SDK::Vec3 cameraPosition = SDK::Vec3();
	inline SDK::Vec3 boneBasePosition = SDK::Vec3();
	inline SDK::Vec3 localPlayerPosition = SDK::Vec3();

	void Start();
	void Stop();

	inline std::vector<PlayerData> playerData;
}