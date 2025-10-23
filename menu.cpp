#include "global.h"

namespace {
	struct MenuPage {
		const char* pageTitle;
		const char* icon;
		void (*renderPage)();
	};

	struct MenuSection {
		const char* title;
		std::span<const MenuPage> pages;
	};

	namespace PageRenderers {
		void Aimbot();
		void ESP();
	}

	constexpr MenuPage COMBAT_PAGES[] = {
		{ "Aimbot", ICON_FA_LOCATION_CROSSHAIRS, &PageRenderers::Aimbot }
	};
	
	constexpr MenuPage Player_ESP_PAGES[] = {
		{ "Player ESP", ICON_FA_STREET_VIEW, &PageRenderers::ESP }
	};
	

	constexpr MenuSection SECTIONS_DATA[] = {
		{ "AimBot", COMBAT_PAGES},
		{ "Player ESP", Player_ESP_PAGES},
	};

	int pageID = 0;
	int sidebarSize = 150;
	static ImVec2 menuSize = { 650 , 380 };
	static ImVec2 topbarSize = { 380 , 40 };
	
	int selectedPageId = 0;
	const std::span<const MenuSection> allSections = SECTIONS_DATA;
	
	const MenuPage* GetCurrentPage() {
		int currentID = 0;

		for (const auto& section : allSections) {
			for (const auto& page : section.pages) {
				if (currentID == selectedPageId) {
					return &page;
				}

				currentID++;
			}
		}

		return nullptr;
	}

	void SetClickThrough(bool clickThrough) {
		LONG_PTR style = GetWindowLongPtr(Render::g_windowHandle, GWL_EXSTYLE);

		if (clickThrough) {
			style |= WS_EX_TRANSPARENT;
		} else {
			style &= ~WS_EX_TRANSPARENT;
		}

		SetWindowLongPtr(Render::g_windowHandle, GWL_EXSTYLE, style);
	}

	static bool menuOpen = true;
	void HandleInput() {
		if (GetAsyncKeyState(VK_INSERT) & 1) {
			menuOpen = !menuOpen;
			SetClickThrough(!menuOpen);
		}
	}

	static const ImGuiWindowFlags mainWindowFlags =
		ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse
		| ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoResize
		| ImGuiWindowFlags_NoBackground;

	static const ImGuiWindowFlags topbarWindowFlags =
		ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse
		| ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoResize
		| ImGuiWindowFlags_NoMove;
}

void Menu::RenderMenu() {
	HandleInput();
	ImGui_ImplDX11_NewFrame();
	ImGui_ImplWin32_NewFrame();
	ImGui::NewFrame();
	{
		Loop::RunLoop();

		if (menuOpen) {
			ImGuiStyle& style = ImGui::GetStyle();

			static ImVec4 colorPick = ImAdd::Hex2RGBA(0xfffff, 1.0f);
			style.Colors[ImGuiCol_SliderGrab] = colorPick;
			style.Colors[ImGuiCol_ScrollbarGrab] = colorPick;

			// topbar
			{
				ImGui::SetNextWindowPos({ static_cast<float>(Render::g_screenWidth / 2) - (topbarSize.x / 2), 0 }, ImGuiCond_Always);
				ImGui::Begin("##topbar", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove);
				{
					ImGui::PushStyleColor(ImGuiCol_Separator, ImAdd::Hex2RGBA(0xfffff, 1.0f));
					{
						ImGui::Text("Simple V1.0");
						ImGui::SameLine();

						ImGui::SeparatorEx(ImGuiSeparatorFlags_Vertical);
						ImGui::SameLine();

						const auto& now = std::chrono::system_clock::now();
						std::string formattedTime = std::format("{:%d-%m-%Y : %I:%M%p}", now);
						ImGui::Text(formattedTime.c_str());
						ImGui::SameLine();

						ImGui::SeparatorEx(ImGuiSeparatorFlags_Vertical);
						ImGui::SameLine();

						const auto& io = ImGui::GetIO();
						ImGui::Text("%.0f FPS", io.Framerate);
					}
					ImGui::PopStyleColor();
				}
				ImGui::End();
			}

			ImGui::SetNextWindowPos({ (Render::g_screenWidth / 2) - (menuSize.x / 2) , (Render::g_screenHeight / 2) - (menuSize.y / 2) }, ImGuiCond_FirstUseEver);
			ImGui::SetNextWindowSize(menuSize);
			ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
			ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0);
			ImGui::Begin("##Echo_main_window", nullptr, mainWindowFlags);
			{
				ImGui::PopStyleVar(2);
				// sidebar
				{
					{
						ImGui::GetWindowDrawList()->AddRectFilled(ImGui::GetWindowPos(), ImGui::GetWindowPos() + ImVec2(sidebarSize, ImGui::GetWindowSize().y), ImGui::GetColorU32(ImGuiCol_ChildBg), style.WindowRounding, ImDrawFlags_RoundCornersLeft);
						ImGui::GetWindowDrawList()->AddRectFilled(ImGui::GetWindowPos() + ImVec2(sidebarSize + style.WindowBorderSize, 0), ImGui::GetWindowPos() + ImGui::GetWindowSize(), ImGui::GetColorU32(ImGuiCol_WindowBg), style.WindowRounding, ImDrawFlags_RoundCornersRight);

						if (style.WindowBorderSize > 0.0f)
						{
							ImGui::GetWindowDrawList()->AddRect(ImGui::GetWindowPos(), ImGui::GetWindowPos() + ImGui::GetWindowSize(), ImGui::GetColorU32(ImGuiCol_Border), style.WindowRounding, 0, style.WindowBorderSize);
							ImGui::GetWindowDrawList()->AddLine(ImGui::GetWindowPos() + ImVec2(sidebarSize, 0), ImGui::GetWindowPos() + ImVec2(sidebarSize, ImGui::GetWindowSize().y), ImGui::GetColorU32(ImGuiCol_Border), style.WindowBorderSize);
						}
					}

					ImGui::BeginChild("##sidebar", ImVec2(sidebarSize, 0), true, ImGuiWindowFlags_NoBackground);
					{
						int selectedPageNum = 0;

						for (const auto& section : allSections) {
							ImAdd::SeparatorText(section.title);
							for (const auto& page : section.pages) {
								ImAdd::RadioButtonIcon(page.icon, page.pageTitle, selectedPageNum, &selectedPageId, ImVec2(-0.1f, 0));
								selectedPageNum++;
							}
						}
					}
					ImGui::EndChild();
				}

				// main content
				{
					ImGui::SameLine(sidebarSize);
					ImGui::BeginChild("##content", ImVec2(0, 0), true, ImGuiWindowFlags_NoBackground);
					{
						ImGui::BeginChild("##titlebar", ImVec2(ImGui::GetWindowSize().x - style.WindowPadding.x * 2, ImGui::GetFontSize() + style.WindowPadding.y * 2), true);
						{
							ImGui::Text("Call Of Duty | Silent Simple External");
						}
						ImGui::EndChild();

						ImGui::BeginChild("##main", ImVec2(0, 0), true);
						{
							const auto* currentPage = GetCurrentPage();
							if (currentPage && currentPage->renderPage) {
								currentPage->renderPage();
							} else {
								ImGui::Text("Select a page from the sidebar.");
							}
						}
						ImGui::EndChild();
					}
					ImGui::EndChild();
				}
			}
			ImGui::End();
		}
	}
	ImGui::EndFrame();

	Render::PresentImGuiFrame();
}

// Page functions...

static int aimTabId = 0;
void PageRenderers::Aimbot() {
	ImAdd::TabBox(
		"##aim_tab_box",
		&aimTabId,
		{
			ICON_FA_PERSON_RIFLE "Aimbot",
			ICON_FA_GEAR "Settings"
		},
		ImVec2(0, ImGui::GetFrameHeight())
	); ImGui::Separator();

	ImAdd::Checkbox("Enable Aimbot", &Config::Aim::enable);
	if (Config::Aim::enable) {
		if (aimTabId == 0) {
			{
				ImAdd::SliderFloat("Smoothing X Axis", &Config::Aim::smoothingX, 1.f, 100.f);
				ImAdd::SliderFloat("Smoothing Y Axis", &Config::Aim::smoothingY, 1.f, 100.f);
			}
			{
				ImAdd::Combo(
					"Target Aimbone",
					&Config::Aim::aimbone,
					"Head\0Neck\0Chest\0Pelvis\0Smart\0"
				);
			}
			{
				ImAdd::ToggleButton("Visible Check", &Config::Aim::visibleCheck);
			}
		} else {			{
				ImAdd::ToggleButton("Target Line", &Config::Aim::targetLine);
				if (Config::Aim::targetLine) {
					ImAdd::ColorEdit4("Target Line Colour", (float*)&Config::Aim::targetLineColor);
				}
			}
			{
				ImAdd::SliderFloat("Maximum Distance", &Config::Aim::maxAimbotDistance, 1.f, 500.f);
			}
			{
				ImAdd::SliderFloat("Fov Radius", &Config::Aim::FOV, 1.f, 400.f);
				ImAdd::ToggleButton("Show FOV Circle", &Config::Aim::showFOV);
				ImAdd::ColorEdit4("FOV Color", (float*)&Config::Aim::FOVisibleColor);
			}
			{
				ImAdd::Hotkey("\t  Aimkey", &Config::Aim::aimkey);
			}
		}
	} else {
		ImGui::Text("Please enable to view settings");
	}
}

static int espTabId = 0;
void PageRenderers::ESP() {
	ImAdd::TabBox(
		"##esp_tab_box",
		&espTabId,
		{
			ICON_FA_EYE " Player ESP",
			ICON_FA_PALETTE "ESP Settings"
		},
		ImVec2(0, ImGui::GetFrameHeight())
	); ImGui::Separator();


	ImAdd::Checkbox("Enable Player ESP", &Config::ESP::enable);
	if (Config::ESP::enable) {
		if (espTabId == 0) {
			ImGui::Spacing(); ImGui::Spacing();
			{
				ImAdd::ToggleButton("Enable Boxes", &Config::ESP::box);
				ImAdd::ToggleButton("Bot & Zombie Boxes", &Config::ESP::Bots);
				if (Config::ESP::box) {
					ImAdd::Combo(
						"Box Type",
						&Config::ESP::boxType,
						"Normal\0Cornered\0"
					);
					ImAdd::ToggleButton("Filled Box", &Config::ESP::boxFilled);
				}
			}
			{
				ImAdd::ToggleButton("FOV Indicators", &Config::ESP::indicator);
				ImAdd::ToggleButton("Nickname", &Config::ESP::nickname);
			    ImAdd::ToggleButton("Health Bar", &Config::ESP::health);
				if (Config::ESP::health) {
					ImAdd::Combo(
						"Health Bar Position",
						&Config::ESP::healthBarPos,
						"Left\0Right\0Top\0Bottom\0"
					);
				}
			}
			{
				ImAdd::ToggleButton("Snaplines", &Config::ESP::snaplines);
				ImAdd::ToggleButton("Distance", &Config::ESP::distance);
				ImAdd::ToggleButton("Skeleton", &Config::ESP::skeleton);
			    ImAdd::SliderInt("Max ESP Distance", &Config::ESP::maxESPDistance, 1, 300);
			}
		} else {
			if (Config::ESP::enable) {
				if (Config::ESP::box) {
					ImGui::Spacing(); ImGui::Spacing();
					{
						ImAdd::ColorEdit4("Box Visible Color", (float*)&Config::ESP::boxVisibleOutlineColor);
						ImAdd::ColorEdit4("Box Invisible Color", (float*)&Config::ESP::boxInvisibleOutlineColor);

						if (Config::ESP::boxFilled) {
							ImAdd::ColorEdit4("Box Filled Visible Color", (float*)&Config::ESP::boxVisibleFilledColor);
							ImAdd::ColorEdit4("Box Filled Invisible Color", (float*)&Config::ESP::boxInvisibleFilledColor);
						}
					}
				}

				if (Config::ESP::nickname) {
					ImGui::Spacing(); ImGui::Spacing();
					{
						ImAdd::ColorEdit4("Nickname Visible Color", (float*)&Config::ESP::nicknameVisibleColor);
						ImAdd::ColorEdit4("Nickname Invisible Color", (float*)&Config::ESP::nicknameInvisibleColor);
					}
				}

				if (Config::ESP::snaplines) {
					ImGui::Spacing(); ImGui::Spacing();
					{
						ImAdd::ColorEdit4("Snaplines Visible Color", (float*)&Config::ESP::snaplinesVisibleColor);
						ImAdd::ColorEdit4("Snaplines Invisible Color", (float*)&Config::ESP::snaplinesInvisibleColor);
					}
				}

				if (Config::ESP::distance) {
					ImGui::Spacing(); ImGui::Spacing();
					{
						ImAdd::ColorEdit4("Distance Visible Color", (float*)&Config::ESP::distanceVisibleColor);
						ImAdd::ColorEdit4("Distance Invisible Color", (float*)&Config::ESP::distanceInvisibleColor);
					}
				}

				if (Config::ESP::skeleton) {
					ImGui::Spacing(); ImGui::Spacing();
					{
						ImAdd::ColorEdit4("Skeleton Visible Color", (float*)&Config::ESP::skeletonVisibleColor);
						ImAdd::ColorEdit4("Skeleton Invisible Color", (float*)&Config::ESP::skeletonInvisibleColor);
					}
				}
			}
		}
	} else {
		ImGui::Text("Please enable to view settings");
	}
}