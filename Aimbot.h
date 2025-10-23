#pragma once

namespace Aimbot {
	inline void MoveMouseTo(const float& x, const float& y) {
		INPUT input { 
			.type = INPUT_MOUSE,
			.mi = {
				.dx = static_cast<LONG>(x),
				.dy = static_cast<LONG>(y),
				.mouseData = 0,
				.dwFlags = MOUSEEVENTF_MOVE | MOUSEEVENTF_VIRTUALDESK,
				.time = 0
			}
		};

		SendInput(1, &input, sizeof(input));
	}

	inline void AimTo(const SDK::Vec2& position) {
		if (!position) {
			return;
		}

		if ((GetAsyncKeyState(Config::Aim::aimkey))) {
			float ScreenCenterX = (Render::g_screenWidth / static_cast<float>(2.f));
			float ScreenCenterY = (Render::g_screenHeight / static_cast<float>(2.f));
			int SmoothX = Config::Aim::smoothingX;
			int SmoothY = Config::Aim::smoothingY;
			float TargetX = 0;
			float TargetY = 0;

			if (position.X != 0) {
				if (position.X > ScreenCenterX) {
					TargetX = -(ScreenCenterX - position.X);
					TargetX /= Config::Aim::smoothingX;
					if (TargetX + ScreenCenterX > ScreenCenterX * 2)
						TargetX = 0;
				}

				if (position.X < ScreenCenterX) {
					TargetX = position.X - ScreenCenterX;
					TargetX /= Config::Aim::smoothingX;
					if (TargetX + ScreenCenterX < 0) 
						TargetX = 0;
				}
			}

			if (position.Y != 0) {
				if (position.Y > ScreenCenterY) {
					TargetY = -(ScreenCenterY - position.Y);
					TargetY /= Config::Aim::smoothingY;
					if (TargetY + ScreenCenterY > ScreenCenterY * 2) 
						TargetY = 0;
				}

				if (position.Y < ScreenCenterY) {
					TargetY = position.Y - ScreenCenterY;
					TargetY /= Config::Aim::smoothingY;
					if (TargetY + ScreenCenterY < 0) 
						TargetY = 0;
				}
			}

			MoveMouseTo(TargetX, TargetY);
		}
	}
}