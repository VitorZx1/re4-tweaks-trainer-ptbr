#include <iostream>
#include "dllmain.h"
#include "Patches.h"
#include "Settings.h"
#include "imgui.h"
#include "imgui\misc\cpp\imgui_stdlib.h"
#include "input.hpp"
#include "ConsoleWnd.h"
#include <FAhashes.h>
#include "Utils.h"
#include "UI_DebugWindows.h"
#include "UI_Utility.h"
#include "Trainer.h"
#include "AudioTweaks.h"
#include "HUDTweaks.h"
#include "../dxvk/src/config.h"

bool bCfgMenuOpen = false;
bool NeedsToRestart = false;
bool bWaitingForHotkey = false;
bool bPauseGameWhileInCfgMenu = true;

int iGCBlurMode = 0;

float fLaserColorPicker[3]{ 0.0f, 0.0f, 0.0f };

ImVec2 PrevRightColumnPos;
ImVec2 PrevLeftColumnPos;

int MenuTipTimer = 500; // cfgMenu tooltip timer

std::string cfgMenuTitle = "re4_tweaks";

std::vector<uint32_t> cfgMenuCombo;

void PauseGame(bool setPaused)
{
	static bool stopFlagsBackedUp = false;
	static int stopFlagsBackup = -1;

	// Disable pausing when not needed or when pausing would casue issues
	bool disable =
		!PlayerPtr() ||
		SubScreenWk->open_flag_2C != 0 ||
		OptionOpenFlag() ||
		GlobalPtr()->playerHpCur_4FB4 == 0 ||
		GlobalPtr()->subHpCur_4FB8 == 0 ||
		EvtMgr->IsAliveEvt(EvtMgr->NowExeEvtName_1C, 0, AliveEvtType::AliveEvtTypeNormal);

	if (disable)
		return;

	if (setPaused && !stopFlagsBackedUp)
	{
		stopFlagsBackup = GlobalPtr()->flags_STOP_0_170[0];
		stopFlagsBackedUp = true;
		GlobalPtr()->flags_STOP_0_170[0] = 0xBFFFFF3F; // Same flags the game sets during its pause screen minus SPF_ID_SYSTEM 
	}
	else if (!setPaused && stopFlagsBackedUp)
	{
		GlobalPtr()->flags_STOP_0_170[0] = stopFlagsBackup;
		stopFlagsBackedUp = false;
	}
}

bool ParseConfigMenuKeyCombo(std::string_view in_combo)
{
	if (in_combo.empty())
		return false;

	cfgMenuCombo.clear();
	cfgMenuCombo = re4t::cfg->ParseKeyCombo(in_combo);

	pInput->register_hotkey({ []() {
		bCfgMenuOpen = !bCfgMenuOpen;

		// Pause game while cfgMenu is open
		PauseGame(bCfgMenuOpen && bPauseGameWhileInCfgMenu);
	}, &cfgMenuCombo });

	return cfgMenuCombo.size() > 0;
}

void cfgMenuRender()
{
	// Min/Max window sizes
	const float min_x = 940.0f * esHook._cur_monitor_dpi;
	const float min_y = 640.0f * esHook._cur_monitor_dpi;

	const float max_x = 1920.0f * esHook._cur_monitor_dpi;
	const float max_y = 1080.0f * esHook._cur_monitor_dpi;

	ImGui::SetNextWindowSizeConstraints(ImVec2(min_x, min_y), ImVec2(max_x, max_y));

	ImGui::Begin("cfgMenu", nullptr, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoTitleBar);
	{
		auto pos = ImGui::GetWindowPos();
		auto draw = ImGui::GetWindowDrawList();

		float leftside_size_x = 200; // Base
		leftside_size_x *= esHook._cur_monitor_dpi;

		float topright_size_y = 71; // Base
		topright_size_y *= re4t::cfg->fFontSizeScale;
		topright_size_y *= esHook._cur_monitor_dpi;

		// Left side BG
		draw->AddRectFilled(ImVec2(pos.x + 0, pos.y + 0), ImVec2(pos.x + leftside_size_x + 1, pos.y + ImGui::GetWindowHeight()), ImGui::GetColorU32(ImGuiCol_WindowBg), 10.f, 5);

		// Right side BG
		draw->AddRectFilled(ImVec2(pos.x + leftside_size_x, pos.y + 0), ImVec2(pos.x + ImGui::GetWindowWidth(), pos.y + ImGui::GetWindowHeight()), ImGui::GetColorU32(ImGuiCol_ChildBg), 8.f, 10);

		// Top right separator
		draw->AddLine(ImVec2(pos.x + leftside_size_x + 10, round(pos.y + topright_size_y)), ImVec2(pos.x + ImGui::GetItemRectSize().x - 15, round(pos.y + topright_size_y)), ImColor(150, 10, 40));

		// Setup tab buttons
		{
			ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
			ImGui::BeginChild("left side", ImVec2(leftside_size_x, 0));
			ImGui::PopStyleColor();

			ImColor icn_color = ImColor(230, 15, 95);

			ImColor active = ImColor(150, 10, 40, 255);
			ImColor inactive = ImColor(31, 30, 31, 0);

			ImVec2 btn_size = ImVec2(leftside_size_x - 28, 31 * re4t::cfg->fFontSizeScale * esHook._cur_monitor_dpi);

			// ImGui font size
			ImGui::SetCursorPos(ImVec2(12, 0));

			ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.51f, 0.00f, 0.14f, 0.00f));
			if (ImGui::Button("-"))
			{
				if (re4t::cfg->fFontSizeScale > 1.0f)
				{
					re4t::cfg->fFontSizeScale -= 0.05f;

					bRebuildFont = true;
					re4t::cfg->HasUnsavedChanges = true;
				}
			}

			ImGui::SameLine();

			if (ImGui::Button("+"))
			{
				if (re4t::cfg->fFontSizeScale < 1.20f)
				{
					re4t::cfg->fFontSizeScale += 0.05f;
					bRebuildFont = true;
					re4t::cfg->HasUnsavedChanges = true;
				}
			}

			ImGui::PopStyleColor();
			ImGui::SameLine();
			ImGui::Text("Tamanho da fonte");

			// cfgMenu title
			ImGui::SetCursorPos(ImVec2(12, 45));

			ImGui::Text(cfgMenuTitle.data());

			ImGui::Dummy(ImVec2(30, 15 * esHook._cur_monitor_dpi));

			// Display
			ImGui::Dummy(ImVec2(0, 13 * esHook._cur_monitor_dpi)); ImGui::SameLine();
			ImGui_TabButton("##display", "Tela", active, inactive, MenuTab::Display, ICON_FA_DESKTOP, icn_color, IM_COL32_WHITE, btn_size);
			ImGui::Spacing();

			// Audio
			ImGui::Dummy(ImVec2(0, 13 * esHook._cur_monitor_dpi)); ImGui::SameLine();
			ImGui_TabButton("##audio", "Audio", active, inactive, MenuTab::Audio, ICON_FA_HEADPHONES, icn_color, IM_COL32_WHITE, btn_size);
			ImGui::Spacing();

			// Mouse
			ImGui::Dummy(ImVec2(0, 13 * esHook._cur_monitor_dpi)); ImGui::SameLine();
			ImGui_TabButton("##mouse", "Mouse", active, inactive, MenuTab::Mouse, ICON_FA_LOCATION_ARROW, icn_color, IM_COL32_WHITE, btn_size);
			ImGui::Spacing();

			// Keyboard
			ImGui::Dummy(ImVec2(0, 13 * esHook._cur_monitor_dpi)); ImGui::SameLine();
			ImGui_TabButton("##keyboard", "Teclado", active, inactive, MenuTab::Keyboard, ICON_FA_KEYBOARD, icn_color, IM_COL32_WHITE, btn_size);
			ImGui::Spacing();

			// Controller
			ImGui::Dummy(ImVec2(0, 13 * esHook._cur_monitor_dpi)); ImGui::SameLine();
			ImGui_TabButton("##controller", "Controle", active, inactive, MenuTab::Controller, ICON_FA_JOYSTICK, icn_color, IM_COL32_WHITE, btn_size);
			ImGui::Spacing();

			// Frame rate
			ImGui::Dummy(ImVec2(0, 13 * esHook._cur_monitor_dpi)); ImGui::SameLine();
			ImGui_TabButton("##framerate", "Taxa de quadros", active, inactive, MenuTab::Framerate, ICON_FA_CHESS_CLOCK, icn_color, IM_COL32_WHITE, btn_size);
			ImGui::Spacing();

			// Gameplay
			ImGui::Dummy(ImVec2(0, 13 * esHook._cur_monitor_dpi)); ImGui::SameLine();
			ImGui_TabButton("##gameplay", "Jogabilidade", active, inactive, MenuTab::Gameplay, ICON_FA_BIOHAZARD, icn_color, IM_COL32_WHITE, btn_size);
			ImGui::Spacing();
			
			// Misc
			ImGui::Dummy(ImVec2(0, 13 * esHook._cur_monitor_dpi)); ImGui::SameLine();
			ImGui_TabButton("##misc", "Diversos", active, inactive, MenuTab::Misc, ICON_FA_COG, icn_color, IM_COL32_WHITE, btn_size);
			ImGui::Spacing();

			// Memory
			ImGui::Dummy(ImVec2(0, 13 * esHook._cur_monitor_dpi)); ImGui::SameLine();
			ImGui_TabButton("##memory", "Memoria", active, inactive, MenuTab::Memory, ICON_FA_CALCULATOR, icn_color, IM_COL32_WHITE, btn_size);
			ImGui::Spacing();

			// Hotkeys
			ImGui::Dummy(ImVec2(0, 13 * esHook._cur_monitor_dpi)); ImGui::SameLine();
			ImGui_TabButton("##hotkeys", "Atalhos", active, inactive, MenuTab::Hotkeys, ICON_FA_LAMBDA, icn_color, IM_COL32_WHITE, btn_size);
			ImGui::Spacing();

			ImGui::Dummy(ImVec2(0, 13 * esHook._cur_monitor_dpi)); ImGui::SameLine();
			if (!re4t::cfg->bTrainerEnable)
			{
				if (ImGui_TabButton("##trainer", "Trainer", active, inactive, MenuTab::Trainer, ICON_FA_SHOE_PRINTS, ImColor(255, 255, 255, 60), ImColor(255, 255, 255, 60), btn_size))
					ImGui::OpenPopup("Menu do Trainer");

				// Always center this window when appearing
				ImVec2 center = ImGui::GetMainViewport()->GetCenter();
				ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

				if (ImGui::BeginPopupModal("Menu do Trainer", NULL, ImGuiWindowFlags_AlwaysAutoResize))
				{
					ImGui::Text("Aviso: esta secao contem cheats e patches que podem prejudicar sua experiencia,\nou quebrar partes do jogo.\n\nTem certeza que deseja usar o menu Trainer?\n\n");
					ImGui::Separator();

					ImGui::SetCursorPos(ImVec2(ImGui::GetWindowWidth() - 265, ImGui::GetCursorPos().y));

					if (ImGui::Button("Sim", ImVec2(120, 0)))
					{
						re4t::cfg->bTrainerEnable = true;
						re4t::cfg->WriteSettings(true);
						ImGui::CloseCurrentPopup();
					}

					ImGui::SetItemDefaultFocus();
					ImGui::SameLine();

					if (ImGui::Button("Cancelar", ImVec2(120, 0)))
					{
						Tab = MenuTab::Display;
						ImGui::CloseCurrentPopup();
					}

					ImGui::EndPopup();
				}

			}
			else
				ImGui_TabButton("##trainer", "Trainer", active, inactive, MenuTab::Trainer, ICON_FA_SHOE_PRINTS, icn_color, IM_COL32_WHITE, btn_size);

			ImGui::Dummy(ImVec2(0.0f, 12.0f * esHook._cur_monitor_dpi));

			// Save/Load
			float sl_btn_size_x = (leftside_size_x / 2) - 18;
			float sl_btn_size_y = 35.0f;
			sl_btn_size_y *= re4t::cfg->fFontSizeScale;
			sl_btn_size_y *= esHook._cur_monitor_dpi;

			ImGui::Dummy(ImVec2(ImGui::GetContentRegionAvail().x - 10 - sl_btn_size_x, ImGui::GetContentRegionAvail().y - 10 - sl_btn_size_y));

			// Separator
			draw->AddLine(ImVec2(ImGui::GetCursorScreenPos().x + 10, ImGui::GetCursorScreenPos().y - 10), ImVec2(ImGui::GetCursorScreenPos().x + leftside_size_x - 20, ImGui::GetCursorScreenPos().y - 10), ImColor(150, 10, 40));

			ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.51f, 0.00f, 0.14f, 0.00f));
			ImGui::Dummy(ImVec2(0, 13 * esHook._cur_monitor_dpi)); ImGui::SameLine();
			if (ImGui::Button(ICON_FA_ERASER" Descartar", ImVec2(sl_btn_size_x, sl_btn_size_y)))
			{
				float oldSize = re4t::cfg->fFontSizeScale;

				re4t::cfg->ReadSettings();

				if (oldSize != re4t::cfg->fFontSizeScale)
					bRebuildFont = true;
			}

			ImGui::SameLine();

			if (ImGui::Button(ICON_FA_CODE" Salvar", ImVec2(sl_btn_size_x, sl_btn_size_y)))
			{
				// Parse key combos on save
				re4t::cfg->ParseHotkeys();

				// Update console title
				con.TitleKeyCombo = re4t::cfg->sConsoleKeyCombo;

				re4t::cfg->WriteSettings(false);
			}

			ImGui::PopStyleColor();

			ImGui::EndChild();
		}

		ImGui::SameLine();

		// Setup top right
		{
			ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
			ImGui::BeginChild("top right", ImVec2(0, topright_size_y));
			ImGui::PopStyleColor();

			// "Pausar jogo" option
			if (ImGui::Checkbox("Pausar jogo", &bPauseGameWhileInCfgMenu))
			{
				PauseGame(bCfgMenuOpen && bPauseGameWhileInCfgMenu);
			}
			if (ImGui::IsItemHovered())
				ImGui::SetTooltip("Mantem o jogo congelado enquanto o menu de configuracao esta aberto");

			ImGui::SameLine();
			ImGui::Text("( Tradução Trainer Feito por Vitor)");

			// Unsaved changes tip
			float tip_offset = 45.0f;
			tip_offset *= re4t::cfg->fFontSizeScale;
			tip_offset *= esHook._cur_monitor_dpi;

			if (re4t::cfg->HasUnsavedChanges)
			{
				ImGui::SameLine();

				const char* txt = "Voce tem alteracoes nao salvas!";

				ImGui::Dummy(ImVec2(ImGui::GetContentRegionAvail().x - ImGui::CalcTextSize(txt).x - tip_offset, ImGui::GetContentRegionAvail().y / 3.0f));
				ImGui::SameLine();
				ImGui::BulletText(txt);
			}

			// Search bar
			ImGui::PushID("#optionsfilter");
			static const std::string searchLabel = ICON_FA_SEARCH + std::string(" Buscar");
			OptionsFilter.Draw2(searchLabel.c_str(), 150.0f * re4t::cfg->fFontSizeScale * esHook._cur_monitor_dpi);
			ImGui::PopID();
			if (ImGui::IsItemHovered())
				ImGui::SetTooltip("Buscar opcoes nesta aba");

			ImGui::SameLine();
			ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.51f, 0.00f, 0.14f, 0.00f));
			if (ImGui::SmallButton(ICON_FA_BACKSPACE))
				OptionsFilter.Clear();
			ImGui::PopStyleColor();

			// Restart tip
			if (NeedsToRestart)
			{
				ImGui::SameLine();

				const char* txt = "As alteracoes feitas exigem reiniciar o jogo!";

				ImGui::Dummy(ImVec2(ImGui::GetContentRegionAvail().x - ImGui::CalcTextSize(txt).x - tip_offset, ImGui::GetContentRegionAvail().y));
				ImGui::SameLine();
				ImGui::BulletText(txt);
			}

			ImGui::EndChild();
		}

		// Setup item view
		{
			ImGui::SetCursorPos(ImVec2(leftside_size_x + 16, topright_size_y + 10));

			ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
			ImGui::BeginChild("right side", ImVec2(0, 0));
			ImGui::PopStyleColor();

			ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(16.f, 16.f));

			int columnCount = 1 + (int)((ImGui::GetWindowWidth() / (716.0f * esHook._cur_monitor_dpi)) * 1.5f);

			if (Tab == MenuTab::Display)
			{
				if (ImGui::BeginTable("Tela", columnCount, ImGuiTableFlags_PadOuterX, ImVec2(ImGui::GetItemRectSize().x - 12, 0)))
				{
					ImGui_ColumnInit();

					// Vulkan
					if ((OptionsFilter.PassFilter("Vulkan") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ImGui::Checkbox("Usar renderizador Vulkan##UseVulkanRenderer", &re4t::dxvk::cfg->bUseVulkanRenderer))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}
						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Ativa o renderizador Vulkan baseado em DXVK, que oferece melhor desempenho em hardware mais novo.");
						ImGui::TextWrapped("(Nao recomendado em GPUs antigas)");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::BeginDisabled(!re4t::dxvk::cfg->bUseVulkanRenderer);

						if (ImGui::Checkbox("Mostrar FPS##ShowFPS", &re4t::dxvk::cfg->bShowFPS))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}

						ImGui::TextWrapped("Mostra um contador de FPS no canto superior esquerdo da tela.");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						if (ImGui::Checkbox("Mostrar carga da GPU##ShowGPULoad", &re4t::dxvk::cfg->bShowGPULoad))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}

						ImGui::TextWrapped("Mostra uma carga estimada da GPU. Pode ser impreciso.");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						if (ImGui::Checkbox("Mostrar informacoes do dispositivo##ShowDeviceInfo", &re4t::dxvk::cfg->bShowDeviceInfo))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}

						ImGui::TextWrapped("Mostra o nome da GPU e a versao do driver.");

						ImGui::EndDisabled();
					}

					// FOVAdditional
					if ((OptionsFilter.PassFilter("FOV") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ImGui::Checkbox("FOV adicional##FOVAdditional", &re4t::cfg->bEnableFOV))
						{
							re4t::cfg->HasUnsavedChanges = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::TextWrapped("Valor adicional de FOV.");
						ImGui::TextWrapped("20 parece bom para a maioria dos casos.");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x - ImGui::CalcTextSize("Controle de FOV").x);
						ImGui::BeginDisabled(!re4t::cfg->bEnableFOV);
						ImGui::SliderFloat("Controle de FOV", &re4t::cfg->fFOVAdditional, 0.0f, 50.0f, "%.0f", ImGuiSliderFlags_AlwaysClamp);
						ImGui::EndDisabled();
						ImGui::PopItemWidth();

						if (!re4t::cfg->bEnableFOV)
							re4t::cfg->fFOVAdditional = 0.0f;
					}

					// FOVAdditional
					if ((OptionsFilter.PassFilter("CameraSmooth") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						ImGui::TextWrapped("Porcentagem de suavizacao da camera");

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::TextWrapped("Ajusta a suavizacao aplicada aos movimentos da camera; alguns podem preferir reduzir este valor.");
						ImGui::TextWrapped("NOTA: definir como 0 nao e recomendado, pois pequenos movimentos da camera ficarao muito bruscos (ex.: quando o personagem sobe uma pequena elevacao)");
						
						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x - ImGui::CalcTextSize("Suavizacao").x);
						if (ImGui::SliderFloat("Suavizacao", &re4t::cfg->fCameraSmoothing, 0.0f, 100.0f, "%.0f", ImGuiSliderFlags_AlwaysClamp))
							Game_SetCameraSmoothness(re4t::cfg->fCameraSmoothing / 100.0f);

						ImGui::PopItemWidth();
					}

					// DisableVsync
					if ((OptionsFilter.PassFilter("DisableVsync") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ImGui::Checkbox("Desativar V-Sync##DisableVsync", &re4t::cfg->bDisableVsync))
						{
							re4t::cfg->HasUnsavedChanges = true;

							// Trigger resolution change to make apply the new v-sync option
							bio4::D3D_SetupResolution(*bio4::g_D3D::Width_1, *bio4::g_D3D::Height_1);
							bio4::ScreenReSize(0x200, 0x1C0);
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Forca o V-Sync a ficar desativado. Por algum motivo, o jogo original nao oferece uma forma funcional de fazer isso.");
					}

					// Aspect ratio tweaks
					if ((OptionsFilter.PassFilter("Aspect ratio UltraWideAspectSupport SideAlignHUD Stretch Black Bars") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						ImGui::Spacing();
						ImGui::TextWrapped("Ajustes de proporcao");

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Suporte ultrawide##UltraWideAspectSupport", &re4t::cfg->bUltraWideAspectSupport);
						ImGui::TextWrapped("Corrige a proporcao incorreta em resolucoes ultrawide, evitando cortes na imagem e HUD fora da tela.");
						ImGui::TextWrapped("(Altere a resolucao para esta opcao fazer efeito)");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::BeginDisabled(!re4t::cfg->bUltraWideAspectSupport);
						if (ImGui::Checkbox("Alinhar HUD na lateral##SideAlignHUD", &re4t::cfg->bSideAlignHUD))
						{
							re4t::cfg->HasUnsavedChanges = true;
							re4t::HUDTweaks::ResetLifeMeter();
						}

						ImGui::TextWrapped("Move o HUD para o lado direito da tela.");

						ImGui::Spacing();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Esticar imagens em tela cheia##StretchFullscreenImages", &re4t::cfg->bStretchFullscreenImages);
						ImGui::TextWrapped("Estica algumas imagens para caber na tela, como imagens exibidas ao ler \"Arquivos\".");

						ImGui::Spacing();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Esticar videos##StretchVideos", &re4t::cfg->bStretchVideos);
						ImGui::TextWrapped("Estica videos pre-renderizados para caber na tela.");
						ImGui::EndDisabled();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui_ItemSeparator2();
						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Remover barras pretas 16:10##Remove16by10BlackBars", &re4t::cfg->bRemove16by10BlackBars);
						ImGui::TextWrapped("Remove barras pretas superiores e inferiores presentes em 16:10. Cortara alguns pixels de cada lado da tela.");
						ImGui::TextWrapped("(Altere a resolucao para esta opcao fazer efeito)");
					}

					// FixDPIScale
					if ((OptionsFilter.PassFilter("FixDPIScale") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ImGui::Checkbox("Corrigir escala DPI##FixDPIScale", &re4t::cfg->bFixDPIScale))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Forca o jogo a rodar com escala DPI normal de 100%%, corrigindo problemas de resolucao para quem usa escala acima de 100%%.");
					}

					// FixDisplayMode
					if ((OptionsFilter.PassFilter("Display Mode") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ImGui::Checkbox("Corrigir modo de exibicao##FixDisplayMode", &re4t::cfg->bFixDisplayMode))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Permite que o jogo use taxas de atualizacao diferentes de 60 Hz em tela cheia, corrigindo tela preta ao iniciar.");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::BeginDisabled(!re4t::cfg->bFixDisplayMode);
						if (ImGui::Checkbox("Mostrar apenas maiores Hz##OnlyShowHighestRefreshRates", &re4t::cfg->bOnlyShowHighestRefreshRates))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}
						ImGui::TextWrapped("Ao usar FixDisplayMode, mostra apenas a maior taxa de atualizacao disponivel para cada resolucao no menu de configuracao do jogo.");
						ImGui::EndDisabled();
					}

					// OverrideLaserColor
					if ((OptionsFilter.PassFilter("OverrideLaserColor RainbowLaser") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Substituir cor do laser##OverrideLaserColor", &re4t::cfg->bOverrideLaserColor);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Substitui a cor das miras laser.");
						ImGui::TextWrapped("Nota: o config.ini original tem uma opcao para alterar alfa/opacidade do laser, mas como ela nao funciona, nao foi incluida aqui.");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::BeginDisabled(!re4t::cfg->bOverrideLaserColor || re4t::cfg->bRainbowLaser);
						ImGui::ColorEdit4("Seletor de cor do laser", fLaserColorPicker, ImGuiColorEditFlags_PickerHueWheel | ImGuiColorEditFlags_NoAlpha | ImGuiColorEditFlags_NoInputs);
						if (ImGui::IsItemEdited())
						{
							re4t::cfg->iLaserR = (int)(fLaserColorPicker[0] * 255.0f);
							re4t::cfg->iLaserG = (int)(fLaserColorPicker[1] * 255.0f);
							re4t::cfg->iLaserB = (int)(fLaserColorPicker[2] * 255.0f);
						}
						ImGui::EndDisabled();

						ImGui::Spacing();

						ImGui::BeginDisabled(!re4t::cfg->bOverrideLaserColor);
						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Laser arco-iris##RainbowLaser", &re4t::cfg->bRainbowLaser);
						ImGui::EndDisabled();

						if (!re4t::cfg->bOverrideLaserColor)
							re4t::cfg->bRainbowLaser = false;
					}

					// RestorePickupTransparency
					if ((OptionsFilter.PassFilter("RestorePickupTransparency") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Restaurar transparencia de coleta##RestorePickupTransparency", &re4t::cfg->bRestorePickupTransparency);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Restaura a transparencia na tela de coleta de item.");
					}

					// DisableBrokenFilter03
					if ((OptionsFilter.PassFilter("DisableBrokenFilter03") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Desativar filtro 03 quebrado##DisableBrokenFilter03", &re4t::cfg->bDisableBrokenFilter03);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Este filtro deveria adicionar brilho extra a certas fontes de fogo, mas foi quebrado no port de Xbox 360, aplicando uma tonalidade laranja em toda a imagem.");
						ImGui::TextWrapped("(se voce usa o HD Project, deve desativar esta opcao)");
					}

					// FixBlurryImage
					if ((OptionsFilter.PassFilter("FixBlurryImage") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Corrigir imagem borrada##FixBlurryImage", &re4t::cfg->bFixBlurryImage);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Corrige um problema de vertex buffer que deixava a imagem levemente borrada, tornando-a mais nitida e clara.");
					}

					// DisableFilmGrain
					if ((OptionsFilter.PassFilter("DisableFilmGrain") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Desativar granulado##DisableFilmGrain", &re4t::cfg->bDisableFilmGrain);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Desativa o granulado de filme presente na maioria das secoes do jogo.");
					}

					// FixWaterScaling
					if ((OptionsFilter.PassFilter("FixWaterScaling") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Melhorar agua##ImproveWater", &re4t::cfg->bImproveWater);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10));
						ImGui::TextWrapped("Melhora alguns efeitos de agua, corrigindo a agua com aspecto gelatinoso em algumas areas.");
						ImGui::TextWrapped("(se voce usa o HD Project, deve desativar esta opcao)");
					}

					// EnableGCBlur
					if ((OptionsFilter.PassFilter("EnableGCBlur") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ImGui::Checkbox("Ativar desfoque GC##EnableGCBlur", &re4t::cfg->bEnableGCBlur))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Restaura o desfoque DoF da versao GC, removido/nao implementado em ports posteriores.");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						if (ImGui::RadioButton("Melhorado", &iGCBlurMode, 0))
							re4t::cfg->bUseEnhancedGCBlur = true;
						ImGui::Indent(29.0);
						ImGui::TextWrapped("Implementacao levemente melhorada para telas modernas de alta definicao.");
						ImGui::Unindent(29.0);

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						if (ImGui::RadioButton("Classico", &iGCBlurMode, 1))
							re4t::cfg->bUseEnhancedGCBlur = false;
						ImGui::Indent(29.0);
						ImGui::TextWrapped("A implementacao original do GC.");
						ImGui::Unindent(29.0);

					}

					// EnableGCScopeBlur
					if ((OptionsFilter.PassFilter("EnableGCScopeBlur") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ImGui::Checkbox("Ativar desfoque de mira GC##EnableGCScopeBlur", &re4t::cfg->bEnableGCScopeBlur))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Restaura o desfoque externo ao usar mira, removido/nao implementado em ports posteriores.");
					}

					// WindowBorderless
					if ((OptionsFilter.PassFilter("WindowBorderless") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ImGui::Checkbox("Janela sem bordas##WindowBorderless", &re4t::cfg->bWindowBorderless))
						{
							re4t::cfg->HasUnsavedChanges = true;

							// Trigger resolution change to apply changes
							if (!*bio4::g_D3D::Fullscreen)
							{
								bio4::D3D_SetupResolution(*bio4::g_D3D::Width_1, *bio4::g_D3D::Height_1);
								bio4::ScreenReSize(0x200, 0x1C0);
							}
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Define se usa janela sem bordas no modo janela.");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui_ItemSeparator2();
						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						if (ImGui::Checkbox("Permitir redimensionar janela##EnableWindowResize", &re4t::cfg->bEnableWindowResize))
						{
							re4t::cfg->HasUnsavedChanges = true;

							// Trigger resolution change to apply changes
							if (!*bio4::g_D3D::Fullscreen)
							{
								bio4::D3D_SetupResolution(*bio4::g_D3D::Width_1, *bio4::g_D3D::Height_1);
								bio4::ScreenReSize(0x200, 0x1C0);
							}
						}

						ImGui::TextWrapped("No modo janela, permite redimensionar a janela arrastando suas bordas.");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui_ItemSeparator2();
						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::TextWrapped("Posicao da janela do jogo no modo janela.");
						ImGui::TextWrapped("-1 usa o padrao do jogo (geralmente posiciona em 0,0)");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::BeginDisabled(re4t::cfg->bRememberWindowPos);
						ImGui::PushItemWidth(150 * re4t::cfg->fFontSizeScale * esHook._cur_monitor_dpi);
						ImGui::InputInt("Pos X", &re4t::cfg->iWindowPositionX);
						ImGui::InputInt("Pos Y", &re4t::cfg->iWindowPositionY);
						ImGui::PopItemWidth();
						ImGui::EndDisabled();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						if (ImGui::Checkbox("Lembrar posicao da janela##RememberWindowPos", &re4t::cfg->bRememberWindowPos))
						{
							re4t::cfg->HasUnsavedChanges = true;

							if (re4t::cfg->bRememberWindowPos)
							{
								RECT rect;
								GetWindowRect(hWindow, &rect);

								re4t::cfg->iWindowPositionX = rect.left;
								re4t::cfg->iWindowPositionY = rect.top;
							}
						}
						ImGui::TextWrapped("Lembra a ultima posicao da janela. Atualiza automaticamente os valores \"Pos X\" e \"Pos Y\" acima.");
					}

					if ((OptionsFilter.PassFilter("RepositionHUD Offset") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						// Reposition HUD
						if (ImGui::Checkbox("Reposicionar HUD##RepositionHUD", &re4t::cfg->bRepositionHUD))
						{
							re4t::cfg->HasUnsavedChanges = true;
							if (re4t::cfg->bRepositionHUD)
								re4t::HUDTweaks::UpdateHUDOffsets();
							else if (re4t::cfg->fHUDOffsetX || re4t::cfg->fHUDOffsetY)
								re4t::HUDTweaks::ResetLifeMeter();
						}
						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Move o HUD de vida em relacao a posicao padrao.");
						ImGui::TextWrapped("(Segure Ctrl para ajustes maiores)");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::BeginDisabled(!re4t::cfg->bRepositionHUD);
						ImGui::PushItemWidth(150 * re4t::cfg->fFontSizeScale * esHook._cur_monitor_dpi);
						if (ImGui::InputFloat("Deslocamento X", &re4t::cfg->fHUDOffsetX, 0.1f, 1.0f))
						{
							re4t::cfg->HasUnsavedChanges = true;
							re4t::HUDTweaks::UpdateHUDOffsets();
						}
						if (ImGui::InputFloat("Deslocamento Y", &re4t::cfg->fHUDOffsetY, 0.1f, 1.0f))
						{
							re4t::cfg->HasUnsavedChanges = true;
							re4t::HUDTweaks::UpdateHUDOffsets();
						}
						ImGui::PopItemWidth();
						ImGui::EndDisabled();
					}

					if ((OptionsFilter.PassFilter("SmallerHUD SmallerActionPrompts") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						//SmallerHUD 
						if (ImGui::Checkbox("HUD menor##SmallerHUD", &re4t::cfg->bSmallerHUD))
						{
							re4t::cfg->HasUnsavedChanges = true;
							re4t::HUDTweaks::ResetLifeMeter();
						}
						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Deixa o HUD de vida menor.");

						// SmallerActionPrompts
						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Prompts de acao menores##SmallerActionPrompts", &re4t::cfg->bSmallerActionPrompts);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Deixa botoes de interacao e prompts de QTE menores.");
					}

					// HideZoomControlHints 
					if ((OptionsFilter.PassFilter("HideZoomControlHints Rifle Scope Binoculars") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Ocultar dicas de zoom##HideZoomControlHints", &re4t::cfg->bHideZoomControlHints);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Oculta lembretes de controle de zoom nas miras de armas e no HUD dos binoculos.");
					}

					ImGui_ColumnFinish();
					ImGui::EndTable();
				}
			}
			
			if (Tab == MenuTab::Audio)
			{
				if (ImGui::BeginTable("Audio", 2, ImGuiTableFlags_PadOuterX, ImVec2(ImGui::GetItemRectSize().x - 12, 0)))
				{
					ImGui_ColumnInit();

					// Audio volume
					if ((OptionsFilter.PassFilter("Audio volume") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						ImGui::Spacing();
						ImGui::TextWrapped("Ajusta o volume do jogo");

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::TextWrapped("Volume de cutscenes tambem afeta dialogos da tela do mercador, pois parecem usar o mesmo sistema.");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x - ImGui::CalcTextSize("Volume de cutscenes").x);
						bool changed = ImGui::SliderInt("Volume geral", &re4t::cfg->iVolumeMaster, 0, 100, "%d", ImGuiSliderFlags_AlwaysClamp);
						changed |= ImGui::SliderInt("Volume da musica", &re4t::cfg->iVolumeBGM, 0, 100, "%d", ImGuiSliderFlags_AlwaysClamp);
						changed |= ImGui::SliderInt("Volume de efeitos", &re4t::cfg->iVolumeSE, 0, 100, "%d", ImGuiSliderFlags_AlwaysClamp);
						changed |= ImGui::SliderInt("Volume de cutscenes", &re4t::cfg->iVolumeCutscene, 0, 100, "%d", ImGuiSliderFlags_AlwaysClamp);
						ImGui::PopItemWidth();

						if (changed)
						{
							re4t::cfg->HasUnsavedChanges = true;
							re4t::AudioTweaks::UpdateVolume();
						}
					}

					// GC sound effects
					if ((OptionsFilter.PassFilter("RestoreGCSoundEffects") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Restaurar sons do GC##RestoreGCSoundEffects", &re4t::cfg->bRestoreGCSoundEffects);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Restaura certos efeitos sonoros alterados em relacao ao GC original.");
						ImGui::TextWrapped("(atualmente altera apenas o som da faca)");
					}

					// SilenceArmoredAshley
					if ((OptionsFilter.PassFilter("SilenceArmoredAshley") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Silenciar Ashley blindada##SilenceArmoredAshley", &re4t::cfg->bSilenceArmoredAshley);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Silencia a roupa blindada da Ashley (\"Especial 2\").");
						ImGui::TextWrapped("Para quem tambem odeia o constante \"Clank Clank Clank\".");
					}

					ImGui_ColumnFinish();
					ImGui::EndTable();
				}
			}
						
			if (Tab == MenuTab::Mouse)
			{
				if (ImGui::BeginTable("Mouse", columnCount, ImGuiTableFlags_PadOuterX, ImVec2(ImGui::GetItemRectSize().x - 12, 0)))
				{
					ImGui_ColumnInit();

					// CameraImprovements
					if ((OptionsFilter.PassFilter("CameraImprovements") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Melhorias de camera##CameraImprovements", &re4t::cfg->bCameraImprovements);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Fornece um pequeno conjunto de ajustes de camera:");

						ImGui::Bullet(); ImGui::SameLine(); ImGui::TextWrapped("Mirar armas na direcao para onde a camera aponta");
						ImGui::Bullet(); ImGui::SameLine(); ImGui::TextWrapped("Impedir reset aleatorio da camera");
						ImGui::Bullet(); ImGui::SameLine(); ImGui::TextWrapped("Permitir movimento completo em 360 graus");
						ImGui::Bullet(); ImGui::SameLine(); ImGui::TextWrapped("Movimento mais suave e responsivo");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::BeginDisabled(!re4t::cfg->bCameraImprovements);
						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Recentralizar camera apos armas##ResetCameraAfterUsingWeapons", &re4t::cfg->bResetCameraAfterUsingWeapons);
						ImGui::TextWrapped("Centraliza a camera apos usar armas.");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Recentralizar camera apos faca##ResetCameraAfterUsingKnife", &re4t::cfg->bResetCameraAfterUsingKnife);
						ImGui::TextWrapped("Centraliza a camera apos usar a faca.");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Recentralizar camera ao correr##ResetCameraWhenRunning", &re4t::cfg->bResetCameraWhenRunning);
						ImGui::TextWrapped("Centraliza a camera quando a tecla de correr e pressionada.");
						ImGui::TextWrapped("Usado apenas se MouseTurning nao estiver ativo.");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x - ImGui::CalcTextSize("Sensibilidade da camera").x);
						ImGui::SliderFloat("Sensibilidade da camera", &re4t::cfg->fCameraSensitivity, 0.50f, 2.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
						ImGui::EndDisabled();
						ImGui::PopItemWidth();
					}

					// UseMouseTurning
					if ((OptionsFilter.PassFilter("UseMouseTurning") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Virar com o mouse##UseMouseTurning", &re4t::cfg->bUseMouseTurning);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Fornece formas alternativas de virar o personagem usando o mouse.");
						ImGui::TextWrapped("O modo de mira \"Moderno\" nas configuracoes do jogo e recomendado.");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::RadioButton("Type A", &re4t::cfg->iMouseTurnType, MouseTurnTypes::TypeA);
						ImGui::Indent(29.0);
						ImGui::TextWrapped("A rotacao do personagem e influenciada pela posicao da camera, parecido com Resident Evil 6.");
						ImGui::TextWrapped("Usar CameraImprovements e recomendado.");
						ImGui::Unindent(29.0);

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::RadioButton("Type B", &re4t::cfg->iMouseTurnType, MouseTurnTypes::TypeB);
						ImGui::Indent(29.0);
						ImGui::TextWrapped("A rotacao do personagem e alterada diretamente pelo mouse, parecido com Resident Evil 5.");
						ImGui::Unindent(29.0);

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x - ImGui::CalcTextSize("Sensibilidade tipo B").x - 60);
						ImGui::BeginDisabled(!(re4t::cfg->bUseMouseTurning && (re4t::cfg->iMouseTurnType == MouseTurnTypes::TypeB)));
						ImGui::Indent(29.0);
						ImGui::SliderFloat("Sensibilidade tipo B", &re4t::cfg->fTurnTypeBSensitivity, 0.50f, 2.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
						ImGui::EndDisabled();
						ImGui::PopItemWidth();
						ImGui::Unindent(29.0);
					}

					// UseRawMouseInput
					if ((OptionsFilter.PassFilter("UseRawMouseInput") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Usar Raw Input do mouse##UseRawMouseInput", &re4t::cfg->bUseRawMouseInput);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Faz o jogo usar Raw Input para mirar e virar (se MouseTurning estiver ativo).");
						ImGui::TextWrapped("Melhora bastante a entrada do mouse removendo aceleracoes negativas/positivas aplicadas pelo jogo e pelo Direct Input.");
						ImGui::TextWrapped("Esta opcao ativa automaticamente o modo de mira \"Moderno\" do jogo e e incompativel com o modo \"Classico\".");
					}

					// DetachCameraFromAim
					if ((OptionsFilter.PassFilter("DetachCameraFromAim") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Separar camera da mira##DetachCameraFromAim", &re4t::cfg->bDetachCameraFromAim);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Ao usar o mouse \"Moderno\", o jogo trava a camera na posicao de mira, fazendo ambos se moverem juntos.");
						ImGui::TextWrapped("Embora isso seja esperado na maioria dos jogos, alguns podem preferir manter o comportamento original da camera com os beneficios da mira \"Moderna\".");
						ImGui::TextWrapped("Ativar isto tambem restaura a oscilacao horizontal da mira perdida quando os devs implementaram a mira \"Moderna\".");
					}

					// FixSniperZoom
					if ((OptionsFilter.PassFilter("FixSniperZoom") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Corrigir zoom de sniper##FixSniperZoom", &re4t::cfg->bFixSniperZoom);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Impede deslocamentos aleatorios da camera apos dar zoom com rifle sniper usando teclado e mouse.");
					}

					// FixSniperFocus
					if ((OptionsFilter.PassFilter("FixSniperFocus") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ImGui::Checkbox("Corrigir foco de sniper##FixSniperFocus", &re4t::cfg->bFixSniperFocus))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Ao aproximar/afastar com rifle sniper, esta opcao deixa a animacao de foco parecida com a do controle.");
						ImGui::TextWrapped("Requer EnableGCBlur ativado.");
					}

					// FixRetryLoadMouseSelector
					if ((OptionsFilter.PassFilter("FixRetryLoadMouseSelector") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Corrigir seletor Retry/Load##FixRetryLoadMouseSelector", &re4t::cfg->bFixRetryLoadMouseSelector);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Impede o jogo de substituir sua selecao na tela \"Retry / Load\" ao mover o mouse antes de confirmar.");
						ImGui::TextWrapped("Esse bug geralmente faz a pessoa voltar ao menu principal por engano, quando queria reiniciar do ultimo checkpoint.");
					}

					ImGui_ColumnFinish();
					ImGui::EndTable();
				}
			}

			if (Tab == MenuTab::Keyboard)
			{
				if (ImGui::BeginTable("Teclado", columnCount, ImGuiTableFlags_PadOuterX, ImVec2(ImGui::GetItemRectSize().x - 12, 0)))
				{
					ImGui_ColumnInit();

					// FallbackToEnglishKeyIcons
					if ((OptionsFilter.PassFilter("FallbackToEnglishKeyIcons") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ImGui::Checkbox("Usar icones de teclas em ingles##FallbackToEnglishKeyIcons", &re4t::cfg->bFallbackToEnglishKeyIcons))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::TextWrapped("O jogo deixa teclas invisiveis em alguns idiomas de teclado nao suportados; ativar isto faz o jogo usar teclas em ingles nesses casos (requer reiniciar)");
					}

					// AllowReloadWithoutAiming_kbm
					if ((OptionsFilter.PassFilter("AllowReloadWithoutAiming") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ImGui::Checkbox("Permitir recarregar sem mirar##AllowReloadWithoutAiming", &re4t::cfg->bAllowReloadWithoutAiming_kbm))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::TextWrapped("Remove a necessidade de estar mirando para recarregar a arma.");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui_ItemSeparator2();
						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Recarregar sem zoom##ReloadWithoutZoom", &re4t::cfg->bReloadWithoutZoom_kbm);

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Nao aproxima a camera ao recarregar sem mirar.");
						ImGui::TextWrapped("Geralmente nao recomendado, pois o zoom disfarca algumas falhas de animacao ao terminar a recarga.");
					}

					ImGui_ColumnFinish();
					ImGui::EndTable();
				}
			}

			if (Tab == MenuTab::Controller)
			{
				if (ImGui::BeginTable("Controle", columnCount, ImGuiTableFlags_PadOuterX, ImVec2(ImGui::GetItemRectSize().x - 12, 0)))
				{
					ImGui_ColumnInit();

					// OverrideControllerSensitivity
					if ((OptionsFilter.PassFilter("OverrideControllerSensitivity") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Substituir sensibilidade do controle##OverrideControllerSensitivity", &re4t::cfg->bOverrideControllerSensitivity);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Altera a sensibilidade do controle. Por algum motivo, o jogo original so tem opcao para mouse.");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x - ImGui::CalcTextSize("Controle de sensibilidade").x);
						ImGui::BeginDisabled(!re4t::cfg->bOverrideControllerSensitivity);
						ImGui::SliderFloat("Controle de sensibilidade", &re4t::cfg->fControllerSensitivity, 0.50f, 4.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
						ImGui::EndDisabled();
						ImGui::PopItemWidth();

						if (!re4t::cfg->bOverrideControllerSensitivity)
							re4t::cfg->fControllerSensitivity = 1.0f;
					}

					// RemoveExtraXinputDeadzone
					if ((OptionsFilter.PassFilter("RemoveExtraXinputDeadzone") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Remover zona morta extra XInput##RemoveExtraXinputDeadzone", &re4t::cfg->bRemoveExtraXinputDeadzone);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Remove zonas mortas desnecessarias adicionadas a controles XInput.");
					}

					// EnableDeadzoneOverride
					if ((OptionsFilter.PassFilter("EnableDeadzoneOverride") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Substituir zona morta##EnableDeadzoneOverride", &re4t::cfg->bOverrideXinputDeadzone);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Altera a zona morta do controle XInput.");
						ImGui::TextWrapped("(Sem relacao com a opcao anterior)");
						ImGui::TextWrapped("O padrao do jogo e 1, mas parece grande demais; por isso usamos 0.4 como padrao.");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x - ImGui::CalcTextSize("Controle de zona morta").x);
						ImGui::BeginDisabled(!re4t::cfg->bOverrideXinputDeadzone);
						ImGui::SliderFloat("Controle de zona morta", &re4t::cfg->fXinputDeadzone, 0.0f, 3.5f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
						ImGui::EndDisabled();
						ImGui::PopItemWidth();

						if (ImGui::IsItemEdited())
							re4t::cfg->HasUnsavedChanges = true;

						if (!re4t::cfg->bOverrideXinputDeadzone)
							re4t::cfg->fXinputDeadzone = 1.0f;
					}

					// SmoothAnalogTurning
					if ((OptionsFilter.PassFilter("SmoothAnalogTurning") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Virada analogica suave##SmoothAnalogTurning", &re4t::cfg->bSmoothAnalogTurning);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Usa entrada analogica direcional para virar ao mover para frente e para tras, parecido com controles tipo A/B de Resident Evil 5.");
					}

					// AllowReloadWithoutAiming_controller
					if ((OptionsFilter.PassFilter("AllowReloadWithoutAiming") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Permitir recarregar sem mirar##AllowReloadWithoutAiming", &re4t::cfg->bAllowReloadWithoutAiming_controller);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Remove a necessidade de estar mirando para recarregar a arma.");
						ImGui::TextWrapped("Aviso: isto tambem muda o botao de recarga conforme o tipo de configuracao do controle, ja que o botao original e usado para correr quando nao esta mirando.");
						
						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Novo botao de recarga (XInput):");
						ImGui::BulletText("Config Type I: B");
						ImGui::BulletText("Config Type II & III: X");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui_ItemSeparator2();
						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Recarregar sem zoom##ReloadWithoutZoom", &re4t::cfg->bReloadWithoutZoom_controller);

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Nao aproxima a camera ao recarregar sem mirar.");
						ImGui::TextWrapped("Geralmente nao recomendado, pois o zoom disfarca algumas falhas de animacao ao terminar a recarga.");
					}

					ImGui_ColumnFinish();
					ImGui::EndTable();
				}
			}

			if (Tab == MenuTab::Framerate)
			{
				if (ImGui::BeginTable("Framerate", columnCount, ImGuiTableFlags_PadOuterX, ImVec2(ImGui::GetItemRectSize().x - 12, 0)))
				{
					ImGui_ColumnInit();

					// FixFallingItemsSpeed
					if ((OptionsFilter.PassFilter("FixFallingItemsSpeed") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Corrigir velocidade de itens caindo##FixFallingItemsSpeed", &re4t::cfg->bFixFallingItemsSpeed);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Corrige a velocidade de queda dos itens em taxas diferentes de 30 FPS, impedindo que caiam em dobro.");
					}

					// FixCompartmentsOpeningSpeed
					if ((OptionsFilter.PassFilter("FixCompartmentsOpeningSpeed") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Corrigir abertura de compartimentos##FixCompartmentsOpeningSpeed", &re4t::cfg->bFixCompartmentsOpeningSpeed);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Corrige a velocidade de abertura de compartimentos como gavetas, armarios, baus, caixas, prateleiras etc.");
					}

					// FixMovingGeometrySpeed
					if ((OptionsFilter.PassFilter("FixMovingGeometrySpeed") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Corrigir velocidade de geometrias##FixMovingGeometrySpeed", &re4t::cfg->bFixMovingGeometrySpeed);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Corrige a velocidade de geometrias moveis como portas, passagens, portoes, tetos etc.");
					}

					// FixTurningSpeed
					if ((OptionsFilter.PassFilter("FixTurningSpeed") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Corrigir velocidade de virada##FixTurningSpeed", &re4t::cfg->bFixTurningSpeed);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Corrige a velocidade de giro para tras em taxas diferentes de 30 FPS.");
					}

					// FixQTE
					if ((OptionsFilter.PassFilter("FixQTE") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Corrigir QTE##FixQTE", &re4t::cfg->bFixQTE);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Em 60 FPS, alguns QTEs exigem apertos extremamente rapidos. Isso piora no Profissional, quase impossibilitando sobreviver ao carrinho da mina e a ponte da estatua.");
						ImGui::TextWrapped("Esta correcao deixa QTEs de apertar rapidamente muito mais tolerantes.");
					}

					// FixAshleyBustPhysics
					if ((OptionsFilter.PassFilter("FixAshleyBustPhysics") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Corrigir fisica da Ashley##FixAshleyBustPhysics", &re4t::cfg->bFixAshleyBustPhysics);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Corrige diferenca entre 30/60 FPS na fisica aplicada a Ashley.");
					}

					// EnableFastMath
					if ((OptionsFilter.PassFilter("EnableFastMath") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ImGui::Checkbox("Ativar matematica rapida##EnableFastMath", &re4t::cfg->bEnableFastMath))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Substitui funcoes matematicas antigas do jogo por equivalentes mais otimizadas.");
						ImGui::TextWrapped("Experimental; pode melhorar a taxa de quadros em algumas areas com quedas.");
					}

					// ReplaceFramelimiter
					if ((OptionsFilter.PassFilter("ReplaceFramelimiter") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ImGui::Checkbox("Substituir limitador de FPS##ReplaceFramelimiter", &re4t::cfg->bReplaceFramelimiter))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Substitui o limitador de 60/30 FPS do jogo por uma versao propria, reduzindo bastante o uso de CPU.");
						ImGui::TextWrapped("(experimental; ainda nao se sabe se o novo limitador se comporta igual ao antigo)");
					}

					// MultithreadFix
					if ((OptionsFilter.PassFilter("MultithreadFix") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ImGui::Checkbox("Correcao multithread##MultithreadFix", &re4t::cfg->bMultithreadFix))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Ativa correcoes para DirectX9 multithread, dando um pequeno ganho de desempenho");
						ImGui::TextWrapped("Experimental; se o jogo travar/congelar, tente desativar esta opcao e jogar novamente.");
					}

					// PrecacheModels
					if ((OptionsFilter.PassFilter("PrecacheModels") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Precarregar modelos##PrecacheModels", &re4t::cfg->bPrecacheModels);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Forca o jogo a carregar em cache todos os modelos da fase apos o carregamento.");
						ImGui::TextWrapped("Pode ajudar com quedas de FPS ao ver um modelo pela primeira vez.");
						ImGui::TextWrapped("(nao totalmente testado; pode causar problemas se a fase tiver muitos modelos)");
						ImGui::TextWrapped("Alteracoes entram em efeito no proximo carregamento de fase.");
					}

					ImGui_ColumnFinish();
					ImGui::EndTable();
				}
			}

			if (Tab == MenuTab::Gameplay)
			{
				if (ImGui::BeginTable("Jogabilidade", columnCount, ImGuiTableFlags_PadOuterX, ImVec2(ImGui::GetItemRectSize().x - 12, 0)))
				{
					ImGui_ColumnInit();

					// AshleyJPCameraAngles
					if ((OptionsFilter.PassFilter("AshleyJPCameraAngles") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Cameras JP da Ashley##AshleyJPCameraAngles", &re4t::cfg->bAshleyJPCameraAngles);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Desbloqueia angulos classicos de camera exclusivos do Japao durante o segmento da Ashley.");
					}

					// SeparateWaysProfessional
					if ((OptionsFilter.PassFilter("SeparateWaysProfessional") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Separate Ways Profissional##SeparateWaysProfessional", &re4t::cfg->bSeparateWaysProfessional);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Adiciona um menu para escolher Normal ou Profissional ao iniciar Separate Ways.");
					}

					// EnableNTSCMode
					if ((OptionsFilter.PassFilter("EnableNTSCMode") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ImGui::Checkbox("Ativar modo NTSC##EnableNTSCMode", &re4t::cfg->bEnableNTSCMode))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Desbloqueia pequenos modificadores de dificuldade antes exclusivos das versoes norte-americanas de console de RE4.");
						ImGui::TextWrapped("Dificuldade adaptativa inicial maior no Normal e Separate Ways, dificuldade fixa maior em Assignment Ada e dificuldade dinamica desbloqueada na vila dos Mercenaries.");
						ImGui::TextWrapped("Tampinhas exigem 3000 pontos no estande de tiro, e a dificuldade Facil e removida do menu inicial.");
					}

					// AllowAshleySuplex
					if ((OptionsFilter.PassFilter("AllowAshleySuplex") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Permitir suplex da Ashley##AllowAshleySuplex", &re4t::cfg->bAllowAshleySuplex);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Permite que Ashley aplique suplex em inimigos em situacoes bem especificas.");
						ImGui::TextWrapped("(antes so era possivel na versao inicial NTSC de GameCube; foi removido nos ports posteriores.)");
					}

					// AllowSellingHandgunSilencer
					if ((OptionsFilter.PassFilter("AllowSellingHandgunSilencer") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ImGui::Checkbox("Permitir vender silenciador##AllowSellingHandgunSilencer", &re4t::cfg->bAllowSellingHandgunSilencer))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Permite vender ao mercador o silenciador de pistola normalmente nao usado.");
					}

					// BalancedChicagoTypewriter
					if ((OptionsFilter.PassFilter("BalancedChicagoTypewriter") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ImGui::Checkbox("Chicago Typewriter balanceada##BalancedChicagoTypewriter", &re4t::cfg->bBalancedChicagoTypewriter))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Altera como a Chicago Typewriter do Leon funciona:");
						ImGui::Bullet(); ImGui::SameLine(); ImGui::TextWrapped("Municao da Chicago Typewriter pode cair de inimigos mortos se a arma estiver no inventario do jogador.");
						ImGui::Bullet(); ImGui::SameLine(); ImGui::TextWrapped("Nao tem mais municao infinita por padrao. Agora a municao infinita faz parte da melhoria exclusiva.");
						ImGui::Bullet(); ImGui::SameLine(); ImGui::TextWrapped("Poder de fogo bastante reduzido. Quando totalmente melhorada, atinge o poder original (10).");
						ImGui::Bullet(); ImGui::SameLine(); ImGui::TextWrapped("Melhorias dela agora estao disponiveis no mercador, e todos os niveis devem vir desbloqueados por padrao.");
					}

					// FixDitmanGlitch
					if ((OptionsFilter.PassFilter("FixDitmanGlitch") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Corrigir glitch Ditman##FixDitmanGlitch", &re4t::cfg->bFixDitmanGlitch);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Corrige o glitch Ditman, que permitia aumentar a velocidade de caminhada.");
					}

					// UseSprintToggle
					if ((OptionsFilter.PassFilter("UseSprintToggle") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Correr por alternancia##UseSprintToggle", &re4t::cfg->bUseSprintToggle);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Faz a tecla de correr funcionar como alternancia em vez de precisar segurar.");
					}

					// DisableAutomaticReload
					if ((OptionsFilter.PassFilter("DisableAutomaticReload") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Desativar recarga automatica##DisableAutomaticReload", &re4t::cfg->bDisableAutomaticReload);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Desativa recarga automatica ao disparar uma arma sem municao.");
					}

					// RifleScreenShake
					if ((OptionsFilter.PassFilter("RifleScreenShake") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ImGui::Checkbox("Tremor ao disparar rifle##RifleScreenShake", &re4t::cfg->bRifleScreenShake))
						{
							re4t::cfg->HasUnsavedChanges = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::TextWrapped("Adiciona tremor de tela ao disparar um rifle.");
					}

					// QTE options
					if ((OptionsFilter.PassFilter("QTE disable automatic") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						// DisableQTE
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Desativar QTE##DisableQTE", &re4t::cfg->bDisableQTE);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Desativa a maioria dos QTEs, fazendo-os passar automaticamente.");

						// AutomaticMashingQTE
						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("QTE de apertar automatico##AutomaticMashingQTE", &re4t::cfg->bAutomaticMashingQTE);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Diferente da opcao anterior, automatiza apenas QTEs de apertar rapidamente. Os prompts ainda aparecem!");
					}

					// Matilda options
					if ((OptionsFilter.PassFilter("AllowMatildaQuickturn LimitMatildaBurst") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						// AllowMatildaQuickturn
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Virada rapida com Matilda##AllowMatildaQuickturn", &re4t::cfg->bAllowMatildaQuickturn);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Permite virar rapidamente o personagem para a direcao da camera ao usar Matilda.");
						ImGui::TextWrapped("(so tem efeito se MouseTurning estiver desativado)");

						// LimitMatildaBurst
						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Limitar rajada da Matilda##LimitMatildaBurst", &re4t::cfg->bLimitMatildaBurst);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Limita a Matilda a uma rajada de tres tiros por acionamento.");
					}

					ImGui_ColumnFinish();
					ImGui::EndTable();
				}
			}

			if (Tab == MenuTab::Misc)
			{
				if (ImGui::BeginTable("Diversos", columnCount, ImGuiTableFlags_PadOuterX, ImVec2(ImGui::GetItemRectSize().x - 12, 0)))
				{
					ImGui_ColumnInit();

					// RestoreDemoVideos
					if ((OptionsFilter.PassFilter("RestoreDemoVideos") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Restaurar videos demo##RestoreDemoVideos", &re4t::cfg->bRestoreDemoVideos);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Restaura a reproducao dos videos demo que tocam quando o jogo fica parado no menu principal ou na tela \"pressione qualquer tecla\" por cerca de 20 segundos.");
						ImGui::TextWrapped("Por padrao, o port de PC inclui apenas um video demo (demo0.sfd/demo0eng.sfd).");
						ImGui::TextWrapped("Porem, se estiverem presentes na pasta BIO4/movie, o re4_tweaks tambem suporta tocar os videos originais do GameCube.");
						ImGui::TextWrapped("Videos demo suportados:");
						ImGui::BulletText("demo0_gc.sfd");
						ImGui::BulletText("demo1_gc.sfd");
						ImGui::Bullet(); ImGui::SameLine(); ImGui::TextWrapped("demo0.sfd/demo0eng.sfd (incluido no jogo original e tambem presente na versao Wii como \"demo2.sfd\")");
					}

					// RestoreAnalogTitleScroll
					if ((OptionsFilter.PassFilter("RestoreAnalogTitleScroll") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Restaurar rolagem analogica do titulo##RestoreAnalogTitleScroll", &re4t::cfg->bRestoreAnalogTitleScroll);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Restaura a capacidade de manipular a rolagem do fundo do menu de titulo pos-Novo Jogo com o analogico direito ou o movimento do mouse.");
						ImGui::TextWrapped("Para teclado e mouse: mova o mouse segurando CTRL.");
					}

					// ViolenceLevelOverride
					if ((OptionsFilter.PassFilter("ViolenceLevelOverride") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						ImGui::Text("Nivel de violencia");

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Permite substituir o nivel de violencia do jogo.");
						ImGui::TextWrapped("Use -1 para manter o padrao do jogo, 0 para modo de baixa violencia (como nas versoes JP/GER) ou 2 para violencia completa.");
						
						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::PushItemWidth(100 * re4t::cfg->fFontSizeScale * esHook._cur_monitor_dpi);
						if (ImGui::InputInt("Substituir nivel de violencia", &re4t::cfg->iViolenceLevelOverride))
						{
							if (re4t::cfg->iViolenceLevelOverride < -1)
								re4t::cfg->iViolenceLevelOverride = -1;

							if (re4t::cfg->iViolenceLevelOverride > 2)
								re4t::cfg->iViolenceLevelOverride = 2;

							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true; // unfortunately required as game only reads pSys from savegame during first loading screen...
						}
						ImGui::PopItemWidth();
					}

					// AllowMafiaLeonCutscenes
					if ((OptionsFilter.PassFilter("AllowMafiaLeonCutscenes") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ImGui::Checkbox("Permitir Leon mafia em cutscenes##AllowMafiaLeonCutscenes", &re4t::cfg->bAllowMafiaLeonCutscenes))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Permite que o jogo exiba a roupa mafia do Leon (\"Especial 2\") nas cutscenes.");
					}

					// SkipIntroLogos
					if ((OptionsFilter.PassFilter("SkipIntroLogos SkipMenuFades") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Pular logos iniciais##SkipIntroLogos", &re4t::cfg->bSkipIntroLogos);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Define se pula os logos de introducao da Capcom etc. ao iniciar o jogo.");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::BeginDisabled(!re4t::cfg->bSkipIntroLogos);
						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Pular fades de menu##SkipMenuFades", &re4t::cfg->bSkipMenuFades);
						ImGui::EndDisabled();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Reduz a duracao de fades/mensagens de menu (ex.: 'Save/Load successful!') e pula o logo inicial \"Resident Evil 4\" / tela \"PRESS ANY KEY\".");
						ImGui::TextWrapped("(so tera efeito quando SkipIntroLogos tambem estiver ativado)");
					}

					// SpeedUpQuitGame
					if ((OptionsFilter.PassFilter("SpeedUpQuitGame") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ImGui::Checkbox("Acelerar sair do jogo##SpeedUpQuitGame", &re4t::cfg->bSpeedUpQuitGame))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Acelera o fade de tela desnecessariamente lento apos pressionar \"Quit\" no menu principal do jogo.");
					}

					// AlwaysShowOriginalTitleBackground
					if ((OptionsFilter.PassFilter("AlwaysShowOriginalTitleBackground") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Sempre mostrar fundo original##AlwaysShowOriginalTitleBackground", &re4t::cfg->bAlwaysShowOriginalTitleBackground);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Depois de zerar o jogo, forca sempre o fundo original do menu principal com Leon e Ashley.");
					}

					// FixSilencedHandgunDescription
					if ((OptionsFilter.PassFilter("FixSilencedHandgunDescription Silencer") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Corrigir descricao da pistola silenciada##FixSilencedHandgunDescription", &re4t::cfg->bFixSilencedHandgunDescription);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Atualiza a descricao da pistola silenciada para mencionar aumento de chance critica apenas quando a pistola estiver totalmente melhorada.");
					}

					// EnableDebugMenu
					if ((OptionsFilter.PassFilter("EnableDebugMenu") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ImGui::Checkbox("Ativar menu debug##EnableDebugMenu", &re4t::cfg->bEnableDebugMenu))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Ativa o menu debug \"tool menu\", presente no jogo mas nao usado, e adiciona algumas entradas personalizadas (\"SAVE GAME\", \"DOF / BLUR MENU\" etc.).");
						ImGui::TextWrapped("Pode ser aberto com a combinacao LT+LS (ou CTRL+F3 no teclado por padrao).");
						ImGui::TextWrapped("Se ativado na build debug 1.0.6, aplica correcoes ao menu debug existente, corrigindo AREA JUMP etc., mas nao adiciona entradas personalizadas por falta de espaco.");
						ImGui::TextWrapped("(pode ter uma chance rara de causar crash por corrupcao de heap ao carregar um save, mas se o jogo carregar bem nao deve haver risco de crash)");
					}

					// ShowGameOutput
					if ((OptionsFilter.PassFilter("ShowGameOutput") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Mostrar saida do jogo##ShowGameOutput", &re4t::cfg->bShowGameOutput);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Exibe os logs/saida debug originais do jogo em uma janela de console. (F2 por padrao)");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						re4t::cfg->HasUnsavedChanges |= ImGui::Checkbox("Salvar saida do jogo##SaveGameOutput", &re4t::cfg->bSaveGameOutput);
						ImGui::TextWrapped("Salva as mensagens de saida do jogo em \"game_output.log\".");
					}

					ImGui_ColumnFinish();
					ImGui::EndTable();
				}
			}

			if (Tab == MenuTab::Memory)
			{
				if (ImGui::BeginTable("Memory", columnCount, ImGuiTableFlags_PadOuterX, ImVec2(ImGui::GetItemRectSize().x - 12, 0)))
				{
					ImGui_ColumnInit();

					// AllowHighResolutionSFD
					if ((OptionsFilter.PassFilter("AllowHighResolutionSFD") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ImGui::Checkbox("Permitir SFD em alta resolucao##AllowHighResolutionSFD", &re4t::cfg->bAllowHighResolutionSFD))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Aloca mais memoria para arquivos de video SFD e escala corretamente a exibicao acima de 512x336.");
						ImGui::TextWrapped("Nao testado acima de 1920x1080.");
					}

					// RaiseVertexAlloc
					if ((OptionsFilter.PassFilter("RaiseVertexAlloc") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ImGui::Checkbox("Aumentar alocacao de vertices##RaiseVertexAlloc", &re4t::cfg->bRaiseVertexAlloc))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Aloca mais memoria para alguns vertex buffers.");
						ImGui::TextWrapped("Isso evita um crash que pode ocorrer ao jogar com FOV alto.");
					}

					// RaiseInventoryAlloc
					if ((OptionsFilter.PassFilter("RaiseInventoryAlloc") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ImGui::Checkbox("Aumentar alocacao do inventario##RaiseInventoryAlloc", &re4t::cfg->bRaiseInventoryAlloc))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::TextWrapped("Aloca mais memoria para a tela de inventario, evitando crashes com modelos high-poly dentro de ss_pzzl.dat.");
					}

					ImGui_ColumnFinish();
					ImGui::EndTable();
				}
			}

			if (Tab == MenuTab::Hotkeys)
			{
				float btn_size_x = 150 * esHook._cur_monitor_dpi;

				if (ImGui::BeginTable("HotkeysTop", 1, ImGuiTableFlags_PadOuterX, ImVec2(ImGui::GetItemRectSize().x - 12, 0)))
				{
					ImGui::TableNextColumn();

					ImGui_BeginBackground();
					ImGui::BeginGroup();
					ImGui::TextWrapped("Combinacoes de teclas para varios recursos do re4_tweaks.");
					ImGui::TextWrapped("A maioria das teclas pode ser combinada. Para combinar, segure uma tecla e pressione outra ao mesmo tempo.");
					ImGui::TextWrapped("(Pressione \"Salvar\" para aplicar as alteracoes.)");
					ImGui::EndGroup();
					ImGui_EndBackground();

					ImGui::EndTable();
				}

				ImGui::Dummy(ImVec2(0.0f, 10.0f));

				if (ImGui::BeginTable("Atalhos", columnCount, ImGuiTableFlags_PadOuterX, ImVec2(ImGui::GetItemRectSize().x - 12, 0)))
				{
					ImGui_ColumnInit();

					// cfgMenu 
					if ((OptionsFilter.PassFilter("config menu") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						ImGui::TextWrapped("Combinacao de teclas para abrir o menu de configuracao do re4_tweaks");
						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::PushID(1);
						if (ImGui::Button(re4t::cfg->sConfigMenuKeyCombo.c_str(), ImVec2(btn_size_x, 0)))
						{
							re4t::cfg->HasUnsavedChanges = true;
							CreateThreadAutoClose(0, 0, (LPTHREAD_START_ROUTINE)&ImGui_SetHotkeyComboThread, &re4t::cfg->sConfigMenuKeyCombo, 0, NULL);
						}
						ImGui::PopID();

						ImGui::SameLine();

						ImGui::TextWrapped("Abrir menu de configuracao");
					}

					// Console
					if ((OptionsFilter.PassFilter("debug console") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						ImGui::TextWrapped("Combinacao de teclas para abrir o console debug do re4_tweaks");
						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::PushID(2);
						if (ImGui::Button(re4t::cfg->sConsoleKeyCombo.c_str(), ImVec2(btn_size_x, 0)))
						{
							re4t::cfg->HasUnsavedChanges = true;
							CreateThreadAutoClose(0, 0, (LPTHREAD_START_ROUTINE)&ImGui_SetHotkeyComboThread, &re4t::cfg->sConsoleKeyCombo, 0, NULL);
						}
						ImGui::PopID();

						ImGui::SameLine();

						ImGui::TextWrapped("Abrir console");
					}

					// Inv flip 
					if ((OptionsFilter.PassFilter("inventory flip") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						ImGui::TextWrapped("Atalhos para virar itens na tela de inventario usando teclado e mouse.");
						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::TextWrapped("Normalmente, pelo teclado, so e possivel girar os itens, nao vira-los. Virar era possivel no port antigo de PC e com controle.");
						ImGui::Spacing();
						ImGui::BulletText("Combinacoes de teclas nao suportadas");
						ImGui::Spacing();
						
						if (ImGui::BeginTable("inv flip", 2))
						{
							ImGui::TableNextColumn();
							ImGui::Spacing();

							// UP
							ImGui::TextWrapped("Virar para CIMA");
							ImGui::PushID(3);
							if (ImGui::Button(re4t::cfg->sFlipItemUp.c_str(), ImVec2(btn_size_x, 0)))
							{
								re4t::cfg->HasUnsavedChanges = true;
								CreateThreadAutoClose(0, 0, (LPTHREAD_START_ROUTINE)&ImGui_SetHotkeyThread, &re4t::cfg->sFlipItemUp, 0, NULL);
							}
							ImGui::PopID();

							ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

							// DOWN
							ImGui::TextWrapped("Virar para BAIXO");
							ImGui::PushID(4);
							if (ImGui::Button(re4t::cfg->sFlipItemDown.c_str(), ImVec2(btn_size_x, 0)))
							{
								re4t::cfg->HasUnsavedChanges = true;
								CreateThreadAutoClose(0, 0, (LPTHREAD_START_ROUTINE)&ImGui_SetHotkeyThread, &re4t::cfg->sFlipItemDown, 0, NULL);
							}
							ImGui::PopID();

							ImGui::TableNextColumn();

							// LEFT
							ImGui::TextWrapped("Virar para ESQUERDA");
							ImGui::PushID(5);
							if (ImGui::Button(re4t::cfg->sFlipItemLeft.c_str(), ImVec2(btn_size_x, 0)))
							{
								re4t::cfg->HasUnsavedChanges = true;
								CreateThreadAutoClose(0, 0, (LPTHREAD_START_ROUTINE)&ImGui_SetHotkeyThread, &re4t::cfg->sFlipItemLeft, 0, NULL);
							}
							ImGui::PopID();

							ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

							// RIGHT
							ImGui::TextWrapped("Virar para DIREITA");
							ImGui::PushID(6);
							if (ImGui::Button(re4t::cfg->sFlipItemRight.c_str(), ImVec2(btn_size_x, 0)))
							{
								re4t::cfg->HasUnsavedChanges = true;
								CreateThreadAutoClose(0, 0, (LPTHREAD_START_ROUTINE)&ImGui_SetHotkeyThread, &re4t::cfg->sFlipItemRight, 0, NULL);
							}
							ImGui::PopID();

							ImGui::EndTable();
						}
					}

					// QTE 
					if ((OptionsFilter.PassFilter("QTE") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						ImGui::TextWrapped("Atalhos para teclas de QTE ao jogar com teclado e mouse.");
						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::TextWrapped("Diferente da forma \"oficial\" via usrpInput.ini, esta opcao tambem altera o prompt na tela para corresponder a tecla escolhida.");
						ImGui::BulletText("Combinacoes de teclas nao suportadas");
						ImGui::Spacing();

						if (ImGui::BeginTable("qtekey", 2))
						{
							ImGui::TableNextColumn();
							ImGui::Spacing();

							// QTE1
							ImGui::TextWrapped("Tecla QTE 1");
							ImGui::PushID(7);
							if (ImGui::Button(re4t::cfg->sQTE_key_1.c_str(), ImVec2(btn_size_x, 0)))
							{
								re4t::cfg->HasUnsavedChanges = true;
								CreateThreadAutoClose(0, 0, (LPTHREAD_START_ROUTINE)&ImGui_SetHotkeyThread, &re4t::cfg->sQTE_key_1, 0, NULL);
							}
							ImGui::PopID();

							ImGui::TableNextColumn();

							// QTE2
							ImGui::TextWrapped("Tecla QTE 2");
							ImGui::PushID(8);
							if (ImGui::Button(re4t::cfg->sQTE_key_2.c_str(), ImVec2(btn_size_x, 0)))
							{
								re4t::cfg->HasUnsavedChanges = true;
								CreateThreadAutoClose(0, 0, (LPTHREAD_START_ROUTINE)&ImGui_SetHotkeyThread, &re4t::cfg->sQTE_key_2, 0, NULL);
							}
							ImGui::PopID();

							ImGui::EndTable();
						}
					}

					// Debug menu
					if ((OptionsFilter.PassFilter("debug menu") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						ImGui::TextWrapped("Combinacao para fazer aparecer o menu debug \"tool menu\".");
						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::TextWrapped("Requer EnableDebugMenu ativado.");
						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::PushID(9);
						if (ImGui::Button(re4t::cfg->sDebugMenuKeyCombo.c_str(), ImVec2(btn_size_x, 0)))
						{
							re4t::cfg->HasUnsavedChanges = true;
							CreateThreadAutoClose(0, 0, (LPTHREAD_START_ROUTINE)&ImGui_SetHotkeyComboThread, &re4t::cfg->sDebugMenuKeyCombo, 0, NULL);
						}
						ImGui::PopID();

						ImGui::SameLine();

						ImGui::TextWrapped("Abrir menu debug");
					}

					// MouseTurningModifier
					if ((OptionsFilter.PassFilter("MouseTurningModifier") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						ImGui::TextWrapped("Modificador de camera MouseTurning.");
						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::TextWrapped("Ao segurar esta combinacao, MouseTurning e ativado/desativado temporariamente.");
						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::PushID(10);
						if (ImGui::Button(re4t::cfg->sMouseTurnModifierKeyCombo.c_str(), ImVec2(btn_size_x, 0)))
						{
							re4t::cfg->HasUnsavedChanges = true;
							CreateThreadAutoClose(0, 0, (LPTHREAD_START_ROUTINE)&ImGui_SetHotkeyComboThread, &re4t::cfg->sMouseTurnModifierKeyCombo, 0, NULL);
						}
						ImGui::PopID();

						ImGui::SameLine();

						ImGui::TextWrapped("Modificador MouseTurning");
					}

					// JetSkiTricks 
					if ((OptionsFilter.PassFilter("JetSkiTricks") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						ImGui::TextWrapped("Combinacao para manobras de salto na sequencia do jet-ski (normalmente RT+LT no controle)");
						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::PushID(11);
						if (ImGui::Button(re4t::cfg->sJetSkiTrickCombo.c_str(), ImVec2(btn_size_x, 0)))
						{
							re4t::cfg->HasUnsavedChanges = true;
							CreateThreadAutoClose(0, 0, (LPTHREAD_START_ROUTINE)&ImGui_SetHotkeyComboThread, &re4t::cfg->sJetSkiTrickCombo, 0, NULL);
						}
						ImGui::PopID();

						ImGui::SameLine();

						ImGui::TextWrapped("Manobra no jet-ski");
					}

					ImGui_ColumnFinish();
					ImGui::EndTable();
				}
			}

			if (Tab == MenuTab::Trainer)
			{
				Trainer_RenderUI(columnCount);
			}

			ImGui::PopStyleVar();

			ImGui::EndChild();
		}

		//
		ImGui::End();
	}
}

void ShowCfgMenuTip()
{
	if (!bCfgMenuOpen)
	{
		const ImGuiViewport* viewport = ImGui::GetMainViewport();
		ImGui::SetNextWindowPos(ImVec2(20, viewport->Pos.y + 20));
		ImGui::SetNextWindowBgAlpha(0.5);

		ImGui::Begin("cfgMenuTip", nullptr, ImGuiWindowFlags_NoDecoration |
			ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoInputs |
			ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing);

		std::string tooltip = std::string("Se quiser ser um forasteiro xiter aperte ") + re4t::cfg->sConfigMenuKeyCombo.c_str();

		ImGui::TextUnformatted(tooltip.data());

		ImGui::End();
	}
}
