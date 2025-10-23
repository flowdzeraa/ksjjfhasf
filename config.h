#pragma once

enum class HealthBarPosition {
	Left,
	Right,
	Top,
	Bottom
};

enum class AimBone {
	Head,
	Neck,
	Chest,
	Pelvis,
	Smart
};

namespace Config {
	namespace Aim {
		inline bool enable = true;
		
		inline float smoothingX = 5.f;
		inline float smoothingY = 5.f;
		inline bool humanisation = true;

		inline float FOV = 120.f;
		inline bool showFOV = true;
		inline ImVec4 FOVisibleColor = ImAdd::Hex2RGBA(0xff00df, 1.f);

		inline int aimkey = VK_RBUTTON;
		inline int aimbone = 1;

		inline bool targetLine = false;
		inline ImVec4 targetLineColor = ImAdd::Hex2RGBA(0xff00df, 1.f);
		
		inline bool visibleCheck = false;
		inline float maxAimbotDistance = 250.f;
	}

	namespace ESP {
		inline bool enable = true;

		inline bool box = false;
		inline int boxType = 1; // 0 is normal, 1 is corner
		inline ImVec4 boxVisibleOutlineColor = ImAdd::Hex2RGBA(0xff00df, 1.f);
		inline ImVec4 boxInvisibleOutlineColor = ImAdd::Hex2RGBA(0xED5858, 1.f);

		inline bool boxFilled = false;
		inline ImVec4 boxVisibleFilledColor = ImAdd::Hex2RGBA(0xff00df, 0.5f);
		inline ImVec4 boxInvisibleFilledColor = boxVisibleFilledColor;

		inline bool indicator = false;
		inline bool Bots = false;

		inline bool nickname = false;
		inline ImVec4 nicknameVisibleColor = ImAdd::Hex2RGBA(0xff00df, 1.f);
		inline ImVec4 nicknameInvisibleColor = ImAdd::Hex2RGBA(0xED5858, 1.f);

		inline bool health = false;
		inline int healthBarPos = 0;

		inline bool snaplines = false;
		inline ImVec4 snaplinesVisibleColor = ImAdd::Hex2RGBA(0xff00df, 1.f);
		inline ImVec4 snaplinesInvisibleColor = ImAdd::Hex2RGBA(0xED5858, 1.f);

		inline bool distance = false;
		inline ImVec4 distanceVisibleColor = ImAdd::Hex2RGBA(0xff00df, 1.f);
		inline ImVec4 distanceInvisibleColor = ImAdd::Hex2RGBA(0xED5858, 1.f);

		inline bool skeleton = false;
		inline ImVec4 skeletonVisibleColor = ImAdd::Hex2RGBA(0xff00df, 1.f);
		inline ImVec4 skeletonInvisibleColor = ImAdd::Hex2RGBA(0xF774F1, 1.f);

		inline int maxESPDistance = 300;
	}

	namespace Settings {

	}

	namespace LootESP {

		inline bool enable = true;

		inline bool Loot = false;
		inline ImVec4 LootVisibleOutlineColor = ImAdd::Hex2RGBA(0xff00df, 1.f);
		inline ImVec4 LootInvisibleOutlineColor = ImAdd::Hex2RGBA(0xED5858, 1.f);
		inline bool Ammo = false;
		inline ImVec4 AmmoVisibleOutlineColor = ImAdd::Hex2RGBA(0xff00df, 1.f);
		inline ImVec4 AmmoInvisibleOutlineColor = ImAdd::Hex2RGBA(0xED5858, 1.f);
		inline bool Plates = false;
		inline ImVec4 PlatesVisibleOutlineColor = ImAdd::Hex2RGBA(0xff00df, 1.f);
		inline ImVec4 PlatesInvisibleOutlineColor = ImAdd::Hex2RGBA(0xED5858, 1.f);
		inline bool Lethals = false;
		inline ImVec4 LethalsVisibleOutlineColor = ImAdd::Hex2RGBA(0xff00df, 1.f);
		inline ImVec4 LethalsInvisibleOutlineColor = ImAdd::Hex2RGBA(0xED5858, 1.f);
		inline bool Contracts = false;
		inline ImVec4 ContractsVisibleOutlineColor = ImAdd::Hex2RGBA(0xff00df, 1.f);
		inline ImVec4 ContractsInvisibleOutlineColor = ImAdd::Hex2RGBA(0xED5858, 1.f);
		inline bool Weapons = false;
		inline ImVec4 WeaponsVisibleOutlineColor = ImAdd::Hex2RGBA(0xff00df, 1.f);
		inline ImVec4 WeaponsInvisibleOutlineColor = ImAdd::Hex2RGBA(0xED5858, 1.f);
		inline bool Cash = false;
		inline ImVec4 CashVisibleOutlineColor = ImAdd::Hex2RGBA(0xff00df, 1.f);
		inline ImVec4 CashInvisibleOutlineColor = ImAdd::Hex2RGBA(0xED5858, 1.f);
		inline bool Boxes = false;
		inline ImVec4 BoxesVisibleOutlineColor = ImAdd::Hex2RGBA(0xff00df, 1.f);
		inline ImVec4 BoxesInvisibleOutlineColor = ImAdd::Hex2RGBA(0xED5858, 1.f);

		inline int maxLESPDistance = 300;
	}

	namespace Exploits {
		inline bool UA = false;
		inline bool NR = false;
		inline bool NS = false;
		inline bool NFlash = false;
		inline bool NSmoke = false;
	}
}