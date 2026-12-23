/* SteamRT GNU ld 2.22 --shared script with measured target .rodata placement
   and expanded .bss input ordering. Two selected weak message-map groups use
   original final-ELF order. Keep the Scout object list in sync with
   Makefile.gameui. */
/* Script for --shared -z combreloc: shared library, combine & sort relocs */
OUTPUT_FORMAT("elf32-i386", "elf32-i386",
	      "elf32-i386")
OUTPUT_ARCH(i386)
ENTRY(_start)
SEARCH_DIR("/usr/i386-linux-gnu/lib32"); SEARCH_DIR("/usr/x86_64-linux-gnu/lib32"); SEARCH_DIR("=/usr/local/lib/i386-linux-gnu"); SEARCH_DIR("=/usr/local/lib32"); SEARCH_DIR("=/lib/i386-linux-gnu"); SEARCH_DIR("=/lib32"); SEARCH_DIR("=/usr/lib/i386-linux-gnu"); SEARCH_DIR("=/usr/lib32"); SEARCH_DIR("=/usr/local/lib"); SEARCH_DIR("=/lib"); SEARCH_DIR("=/usr/lib");
SECTIONS
{
  /* Read-only sections, merged into text segment: */
  . = SEGMENT_START("text-segment", 0) + SIZEOF_HEADERS;
  .note.gnu.build-id : { *(.note.gnu.build-id) }
  .hash           : { *(.hash) }
  .gnu.hash       : { *(.gnu.hash) }
  .dynsym         : { *(.dynsym) }
  .dynstr         : { *(.dynstr) }
  .gnu.version    : { *(.gnu.version) }
  .gnu.version_d  : { *(.gnu.version_d) }
  .gnu.version_r  : { *(.gnu.version_r) }
  .rel.dyn        :
    {
      *(.rel.init)
      *(.rel.text .rel.text.* .rel.gnu.linkonce.t.*)
      *(.rel.fini)
      *(.rel.rodata .rel.rodata.* .rel.gnu.linkonce.r.*)
      *(.rel.data.rel.ro* .rel.gnu.linkonce.d.rel.ro.*)
      *(.rel.data .rel.data.* .rel.gnu.linkonce.d.*)
      *(.rel.tdata .rel.tdata.* .rel.gnu.linkonce.td.*)
      *(.rel.tbss .rel.tbss.* .rel.gnu.linkonce.tb.*)
      *(.rel.ctors)
      *(.rel.dtors)
      *(.rel.got)
      *(.rel.bss .rel.bss.* .rel.gnu.linkonce.b.*)
      *(.rel.ifunc)
    }
  .rel.plt        :
    {
      *(.rel.plt)
      *(.rel.iplt)
    }
  .init           :
  {
    KEEP (*(.init))
  } =0x90909090
  .plt            : { *(.plt) *(.iplt) }
  .text           :
  {
    *(.text.unlikely .text.*_unlikely)
    *(.text.exit .text.exit.*)
    *(.text.startup .text.startup.*)
    *(.text.hot .text.hot.*)
    /usr/lib/gcc/x86_64-linux-gnu/5/../../../i386-linux-gnu/crti.o(.text .stub .text.* .gnu.linkonce.t.*)
    /usr/lib/gcc/x86_64-linux-gnu/5/32/crtbeginS.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/CareerBaseFrame.o(.text)
    build/scout/GameUI/CareerBaseFrame.o(.text._ZNK11CCareerGame13GetDifficultyEv)
    build/scout/GameUI/CareerBaseFrame.o(.text._ZN5vgui25Panel9GetVPanelEv)
    build/scout/GameUI/CareerBaseFrame.o(.text._ZN5vgui25Panel8GetPanelEv)
    build/scout/GameUI/CareerBaseFrame.o(.text._ZN5vgui26Button8OnHotkeyEv)
    build/scout/GameUI/CareerBaseFrame.o(.text._ZN13CCareerButtonD2Ev)
    build/scout/GameUI/CareerBaseFrame.o(.text._ZN13CCareerButtonD0Ev)
    build/scout/GameUI/CareerBaseFrame.o(.text._ZN14CAutosaveLabelD2Ev)
    build/scout/GameUI/CareerBaseFrame.o(.text._ZN14CAutosaveLabelD0Ev)
    build/scout/GameUI/CareerBaseFrame.o(.text._ZN5vgui25Frame13GetMessageMapEv)
    build/scout/GameUI/CareerBaseFrame.o(.text._ZN5vgui25Label13GetMessageMapEv)
    build/scout/GameUI/CareerBaseFrame.o(.text._ZN5vgui26Button13GetMessageMapEv)
    build/scout/GameUI/CareerBaseFrame.o(.text._ZN15CPanelListPanel13GetMessageMapEv)
    build/scout/GameUI/CareerBaseFrame.o(.text._ZN21CCareerPanelListPanelD2Ev)
    build/scout/GameUI/CareerBaseFrame.o(.text._ZN21CCareerPanelListPanelD0Ev)
    build/scout/GameUI/CareerBaseFrame.o(.text._ZN10CUtlVectorIPN5vgui25PanelEED2Ev)
    build/scout/GameUI/CareerBaseFrame.o(.text._ZN10CUtlVectorIPN5vgui25PanelEE12InsertBeforeEiRKS2_)
    build/scout/GameUI/CareerBaseFrame.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/CareerBotFrame.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/CareerBox.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/CareerGame.o(.text.unlikely)
    build/scout/GameUI/CareerGame.o(.text.startup)
    build/scout/GameUI/CareerGame.o(.text)
    build/scout/GameUI/CareerGame.o(.text._ZN14IBaseInterfaceD2Ev)
    build/scout/GameUI/CareerGame.o(.text._ZN13CCareerUITask10IsCompleteEv)
    build/scout/GameUI/CareerGame.o(.text._ZN13CCareerUITask11GetTaskNameEv)
    build/scout/GameUI/CareerGame.o(.text._ZN13CCareerUITask5ResetEv)
    build/scout/GameUI/CareerGame.o(.text._ZN13CCareerUITask3SetEb)
    build/scout/GameUI/CareerGame.o(.text._ZN13CCareerUITask10StartRoundEv)
    build/scout/GameUI/CareerGame.o(.text._ZNK13CCareerUITask13GetWeaponNameEv)
    build/scout/GameUI/CareerGame.o(.text._ZNK13CCareerUITask9GetRepeatEv)
    build/scout/GameUI/CareerGame.o(.text._ZNK13CCareerUITask11MustSurviveEv)
    build/scout/GameUI/CareerGame.o(.text._ZNK13CCareerUITask6InARowEv)
    build/scout/GameUI/CareerGame.o(.text._ZN13CCareerUITask10SetPartialEi)
    build/scout/GameUI/CareerGame.o(.text._ZN11CCareerGame19GetReputationGainedEv)
    build/scout/GameUI/CareerGame.o(.text._ZN11CCareerGame18GetNumMapsUnlockedEv)
    build/scout/GameUI/CareerGame.o(.text._ZN11CCareerGame16GetWinfastLengthEv)
    build/scout/GameUI/CareerGame.o(.text._ZN14IBaseInterfaceD0Ev)
    build/scout/GameUI/CareerGame.o(.text._ZN28CCareerProfileDifficultyDataD2Ev)
    build/scout/GameUI/CareerGame.o(.text._ZNSt6vectorIP16CCareerCharacterSaIS1_EE19_M_emplace_back_auxIJRKS1_EEEvDpOT_)
    build/scout/GameUI/CareerGame.o(.text._ZNSt6vectorIP9CvarLatchSaIS1_EE12emplace_backIJS1_EEEvDpOT_)
    build/scout/GameUI/CareerGame.o(.text._ZNSt6vectorIP10CCareerMapSaIS1_EEaSERKS3_)
    build/scout/GameUI/CareerGame.o(.text._ZNSt6vectorIS_IP10CCareerMapSaIS1_EESaIS3_EEaSERKS5_)
    build/scout/GameUI/CareerGame.o(.text._ZSt13__adjust_heapIN9__gnu_cxx17__normal_iteratorIPP16CCareerCharacterSt6vectorIS3_SaIS3_EEEEiS3_NS0_5__ops15_Iter_less_iterEEvT_T0_SC_T1_T2_)
    build/scout/GameUI/CareerGame.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/CareerGameTasks.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/CareerMapFrame.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/CareerProfile.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/CareerProfileFrame.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/BackgroundMenuButton.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/BasePanel.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/BitmapButton.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/CDKeyEntryDialog.ordered.o(.text)
    build/scout/GameUI/CDKeyEntryDialog.ordered.o(.text._ZN10CTaskFrame17GetPanelClassNameEv)
    build/scout/GameUI/CDKeyEntryDialog.ordered.o(.text._ZN17CCDKeyEntryDialog17GetPanelClassNameEv)
    build/scout/GameUI/CDKeyEntryDialog.ordered.o(.text._ZN15CloseMessageBox7OnCloseEv)
    build/scout/GameUI/CDKeyEntryDialog.ordered.o(.text._ZN10CTaskFrameD2Ev)
    build/scout/GameUI/CDKeyEntryDialog.ordered.o(.text._ZN10CTaskFrameD0Ev)
    build/scout/GameUI/CDKeyEntryDialog.ordered.o(.text._ZN10CTaskFrame13GetMessageMapEv)
    build/scout/GameUI/CDKeyEntryDialog.ordered.o(.text._ZN17CCDKeyEntryDialog13GetMessageMapEv)
    build/scout/GameUI/CDKeyEntryDialog.ordered.o(.text._ZN5vgui210MessageBox13GetMessageMapEv)
    build/scout/GameUI/CDKeyEntryDialog.ordered.o(.text._ZN5vgui29TextEntry13GetMessageMapEv)
    build/scout/GameUI/CDKeyEntryDialog.ordered.o(.text._ZN19CUpperCaseTextEntryD2Ev)
    build/scout/GameUI/CDKeyEntryDialog.ordered.o(.text._ZN19CUpperCaseTextEntryD0Ev)
    build/scout/GameUI/CDKeyEntryDialog.ordered.o(.text._ZN15CloseMessageBoxD2Ev)
    build/scout/GameUI/CDKeyEntryDialog.ordered.o(.text._ZN15CloseMessageBoxD0Ev)
    build/scout/GameUI/CDKeyEntryDialog.ordered.o(.text._ZN10CTaskFrame8SetTitleEPKcb)
    build/scout/GameUI/CDKeyEntryDialog.ordered.o(.text._ZN10CUtlVectorIN5vgui216MessageMapItem_tEE12InsertBeforeEiRKS1_)
    build/scout/GameUI/CDKeyEntryDialog.ordered.o(.text._ZN19CUpperCaseTextEntry10OnKeyTypedEw)
    build/scout/GameUI/CDKeyEntryDialog.ordered.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/CreateMultiplayerGameBotPage.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/CreateMultiplayerGameDialog.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/CreateMultiplayerGameGameplayPage.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/CreateMultiplayerGameServerPage.ordered.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/CvarLatch.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/DemoEditDialog.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/DemoEventsDialog.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/DemoPlayerDialog.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/DemoPlayerFileDialog.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/DottedLabel.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/GameConsole.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/GameUI_Interface.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/ImageButton.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/labelslidercombo.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/LoadingDialog.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/LogoFile.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/ModInfo.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/MusicManager.ordered.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/RefreshSteamLogin.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/RunGameEngine.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/ScriptObject.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/Sys_Utils.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/Taskbar.ordered.o(.text)
    build/scout/GameUI/Taskbar.ordered.o(.text._ZN8CTaskbar17GetPanelClassNameEv)
    build/scout/GameUI/Taskbar.ordered.o(.text._ZN9CGameMenu16LayoutMenuBorderEv)
    build/scout/GameUI/Taskbar.ordered.o(.text._ZN13CGameMenuItem7SetTextEPKc)
    build/scout/GameUI/Taskbar.ordered.o(.text._ZN13CGameMenuItemD2Ev)
    build/scout/GameUI/Taskbar.ordered.o(.text._ZN13CGameMenuItemD0Ev)
    build/scout/GameUI/Taskbar.ordered.o(.text._ZN13CGameMenuItem10OnDisarmedEv)
    build/scout/GameUI/Taskbar.ordered.o(.text._ZN13CGameMenuItem7OnArmedEv)
    build/scout/GameUI/Taskbar.ordered.o(.text._ZN13CGameMenuItem7SetTextEPKw)
    build/scout/GameUI/Taskbar.ordered.o(.text._ZN8CTaskbar13GetMessageMapEv)
    build/scout/GameUI/Taskbar.ordered.o(.text._ZN5vgui24Menu13GetMessageMapEv)
    build/scout/GameUI/Taskbar.ordered.o(.text._ZN5vgui28MenuItem13GetMessageMapEv)
    build/scout/GameUI/Taskbar.ordered.o(.text._ZN5vgui28QueryBox13GetMessageMapEv)
    build/scout/GameUI/Taskbar.ordered.o(.text._ZN14CConsoleButton13GetMessageMapEv)
    build/scout/GameUI/Taskbar.ordered.o(.text._ZN22CGameMenuItemHighlightD2Ev)
    build/scout/GameUI/Taskbar.ordered.o(.text._ZN22CGameMenuItemHighlightD0Ev)
    build/scout/GameUI/Taskbar.ordered.o(.text._ZN21CGameMenuItemHelpTextD2Ev)
    build/scout/GameUI/Taskbar.ordered.o(.text._ZN21CGameMenuItemHelpTextD0Ev)
    build/scout/GameUI/Taskbar.ordered.o(.text._ZN22CGameMenuItemHighlight13PerformLayoutEv)
    build/scout/GameUI/Taskbar.ordered.o(.text._ZN9CGameMenuD2Ev)
    build/scout/GameUI/Taskbar.ordered.o(.text._ZN9CGameMenuD0Ev)
    build/scout/GameUI/Taskbar.ordered.o(.text._ZN9CGameMenu7OnThinkEv)
    build/scout/GameUI/Taskbar.ordered.o(.text._ZN14CareerQueryBoxD2Ev)
    build/scout/GameUI/Taskbar.ordered.o(.text._ZN14CareerQueryBoxD0Ev)
    build/scout/GameUI/Taskbar.ordered.o(.text._ZN14CConsoleButtonD2Ev)
    build/scout/GameUI/Taskbar.ordered.o(.text._ZN14CConsoleButtonD0Ev)
    build/scout/GameUI/Taskbar.ordered.o(.text._ZN9CGameMenu11AddMenuItemEPKcS1_S1_PN5vgui25PanelES1_P9KeyValues)
    build/scout/GameUI/Taskbar.ordered.o(.text._ZN9CGameMenu11AddMenuItemEPKcS1_P9KeyValuesPN5vgui25PanelES1_S3_)
    build/scout/GameUI/Taskbar.ordered.o(.text._ZN9CGameMenu10SetVisibleEb)
    build/scout/GameUI/Taskbar.ordered.o(.text._ZN13CGameMenuItem13PerformLayoutEv)
    build/scout/GameUI/Taskbar.ordered.o(.text._ZN13CGameMenuItem19ApplySchemeSettingsEPN5vgui27ISchemeE)
    build/scout/GameUI/Taskbar.ordered.o(.text._ZN22CGameMenuItemHighlight19ApplySchemeSettingsEPN5vgui27ISchemeE)
    build/scout/GameUI/Taskbar.ordered.o(.text._ZN21CGameMenuItemHelpText19ApplySchemeSettingsEPN5vgui27ISchemeE)
    build/scout/GameUI/Taskbar.ordered.o(.text._ZN9CGameMenu11OnKillFocusEv)
    build/scout/GameUI/Taskbar.ordered.o(.text._ZN9CGameMenu9OnCommandEPKc)
    build/scout/GameUI/Taskbar.ordered.o(.text._ZN9CGameMenu19ApplySchemeSettingsEPN5vgui27ISchemeE)
    build/scout/GameUI/Taskbar.ordered.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/TaskButton.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/TextEntryBox.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/VGuiSystemModuleLoader.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/BitmapImagePanel.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/CommandCheckButton.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/CvarNegateCheckButton.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/CvarSlider.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/CvarTextEntry.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/CvarToggleCheckButton.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/KeyToggleCheckButton.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/LabeledCommandComboBox.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/PanelListPanel.ordered.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/vcontrolslistpanel.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/ContentControlDialog.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/GameConsoleDialog.ordered.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/HelpDialog.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/LoadGameDialog.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/MultiplayerAdvancedDialog.ordered.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/NewGameDialog.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/PlayerListDialog.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/SaveGameDialog.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/OptionsDialog.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/OptionsSubAdvanced.ordered.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/OptionsSubAudio.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/OptionsSubKeyboard.ordered.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/OptionsSubMouse.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/OptionsSubMultiplayer.ordered.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/OptionsSubVideo.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/OptionsSubVoice.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/public/interface.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/public/checksum_md5.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/public/UtlBuffer.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/public/utlsymbol.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/common/BaseSystemModule.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/common/ObjectList.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/common/parsemsg.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/common/Random.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/game_shared/shared_util.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/game_shared/bot/bot_profile.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/HLTV/common/DirectorCmd.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/HLTV/common/byteorder.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/HLTV/common/BitBuffer.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/HLTV/common/common.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/CareerDefinitions.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/GameUI/CareerProfileButton.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/BitmapImagePanel.ordered.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/BuildGroup.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/Button.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/CheckButton.ordered.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/ComboBox.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/controls.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/EditablePanel.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/FocusNavGroup.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/Frame.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/Image.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/ImagePanel.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/Label.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/ListPanel.ordered.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/Menu.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/MenuButton.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/MenuItem.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/MessageBox.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/Panel.ordered.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/PanelHorizListPanel.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/ProgressBar.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/PropertyDialog.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/PropertyPage.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/PropertySheet.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/QueryBox.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/RadioButton.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/RichText.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/ScrollBar.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/ScrollBarSlider.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/SectionedListPanel.o(.text)
    build/scout/vgui2/controls/SectionedListPanel.o(.text._ZN5vgui218SectionedListPanel17GetPanelClassNameEv)
    build/scout/vgui2/controls/SectionedListPanel.o(.text._ZN5vgui214CSectionHeader17GetPanelClassNameEv)
    build/scout/vgui2/controls/SectionedListPanel.o(.text._ZN5vgui211CItemButton17GetPanelClassNameEv)
    build/scout/vgui2/controls/SectionedListPanel.o(.text._ZN5vgui211CItemButton17SetOverrideColorsEb)
    build/scout/vgui2/controls/SectionedListPanel.o(.text._ZN5vgui214CSectionHeaderD2Ev)
    build/scout/vgui2/controls/SectionedListPanel.o(.text._ZN5vgui214CSectionHeaderD0Ev)
    build/scout/vgui2/controls/SectionedListPanel.o(.text._ZN5vgui211CItemButton11OnKillFocusEv)
    build/scout/vgui2/controls/SectionedListPanel.o(.text._ZN5vgui211CItemButton10OnSetFocusEv)
    build/scout/vgui2/controls/SectionedListPanel.o(.text._ZN5vgui214CSectionHeader5PaintEv)
    build/scout/vgui2/controls/SectionedListPanel.o(.text._ZN5vgui214CSectionHeader13GetMessageMapEv)
    build/scout/vgui2/controls/SectionedListPanel.o(.text._ZN5vgui211CItemButton13GetMessageMapEv)
    build/scout/vgui2/controls/SectionedListPanel.o(.text._ZN5vgui211CItemButton15PaintBackgroundEv)
    build/scout/vgui2/controls/SectionedListPanel.o(.text._ZN5vgui211CItemButtonD0Ev)
    build/scout/vgui2/controls/SectionedListPanel.o(.text._ZN5vgui211CItemButtonD2Ev)
    build/scout/vgui2/controls/SectionedListPanel.o(.text._ZN10CUtlVectorIN5vgui218SectionedListPanel9section_tEED2Ev)
    build/scout/vgui2/controls/SectionedListPanel.o(.text._ZN14CUtlLinkedListIPN5vgui211CItemButtonEiED2Ev)
    build/scout/vgui2/controls/SectionedListPanel.o(.text._ZN10CUtlVectorIPN5vgui211CItemButtonEE12InsertBeforeEiRKS2_)
    build/scout/vgui2/controls/SectionedListPanel.o(.text._ZN10CUtlVectorIPN5vgui29TextImageEE12InsertBeforeEiRKS2_)
    build/scout/vgui2/controls/SectionedListPanel.o(.text._ZN14CUtlLinkedListIPN5vgui211CItemButtonEiE4FreeEi)
    build/scout/vgui2/controls/SectionedListPanel.o(.text._ZN5vgui211CItemButton13PerformLayoutEv)
    build/scout/vgui2/controls/SectionedListPanel.o(.text._ZN5vgui214CSectionHeader19ApplySchemeSettingsEPNS_7ISchemeE)
    build/scout/vgui2/controls/SectionedListPanel.o(.text._ZN5vgui211CItemButton19ApplySchemeSettingsEPNS_7ISchemeE)
    build/scout/vgui2/controls/SectionedListPanel.o(.text._ZN5vgui214CSectionHeader13PerformLayoutEv)
    build/scout/vgui2/controls/SectionedListPanel.o(.text._ZN5vgui211CItemButton14OnMousePressedENS_9MouseCodeE)
    build/scout/vgui2/controls/SectionedListPanel.o(.text._ZN5vgui211CItemButton20OnMouseDoublePressedENS_9MouseCodeE)
    build/scout/vgui2/controls/SectionedListPanel.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/Slider.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/TestScriptController.ordered.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/TextEntry.ordered.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/TextImage.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/ToggleButton.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/Tooltip.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/URLLabel.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/public/characterset.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/public/filesystem_helpers.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/public/KeyValues.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/public/MemPool.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/AnimatingImagePanel.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/BuildModeDialog.ordered.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/Divider.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/HTML.ordered.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/ImageList.o(.text .stub .text.* .gnu.linkonce.t.*)
    build/scout/vgui2/controls/PanelListPanel.o(.text .stub .text.* .gnu.linkonce.t.*)
    *(.text .stub .text.* .gnu.linkonce.t.*)
    /* .gnu.warning sections are handled specially by elf32.em.  */
    *(.gnu.warning)
  } =0x90909090
  .fini           :
  {
    KEEP (*(.fini))
  } =0x90909090
  PROVIDE (__etext = .);
  PROVIDE (_etext = .);
  PROVIDE (etext = .);
  /* Prefer the measured readonly-data base when the emitted code fits.
     Larger recovering code uses the next natural 32-byte boundary instead
     of overlapping .text/.fini. Report that placement delta as incomplete
     layout fidelity; the gap is never counted as recovered .text bytes. */
  .rodata MAX(0x138a60, ALIGN(., 32)) : { *(.rodata .rodata.* .gnu.linkonce.r.*) }
  .rodata1        : { *(.rodata1) }
  .eh_frame_hdr : { *(.eh_frame_hdr) }
  .eh_frame       : ONLY_IF_RO { KEEP (*(.eh_frame)) }
  .gcc_except_table   : ONLY_IF_RO { *(.gcc_except_table
  .gcc_except_table.*) }
  /* These sections are generated by the Sun/Oracle C++ compiler.  */
  .exception_ranges   : ONLY_IF_RO { *(.exception_ranges
  .exception_ranges*) }
  /* Adjust the address for the data segment.  We want to adjust up to
     the same address within the page on the next page up.  */
  . = ALIGN (CONSTANT (MAXPAGESIZE)) - ((CONSTANT (MAXPAGESIZE) - .) & (CONSTANT (MAXPAGESIZE) - 1)); . = DATA_SEGMENT_ALIGN (CONSTANT (MAXPAGESIZE), CONSTANT (COMMONPAGESIZE));
  /* Exception handling  */
  .eh_frame       : ONLY_IF_RW { KEEP (*(.eh_frame)) }
  .gcc_except_table   : ONLY_IF_RW { *(.gcc_except_table .gcc_except_table.*) }
  .exception_ranges   : ONLY_IF_RW { *(.exception_ranges .exception_ranges*) }
  /* Thread Local Storage sections  */
  .tdata	  : { *(.tdata .tdata.* .gnu.linkonce.td.*) }
  .tbss		  : { *(.tbss .tbss.* .gnu.linkonce.tb.*) *(.tcommon) }
  .preinit_array     :
  {
    KEEP (*(.preinit_array))
  }
  .init_array     :
  {
    KEEP (*(SORT_BY_INIT_PRIORITY(.init_array.*) SORT_BY_INIT_PRIORITY(.ctors.*)))
    KEEP (*(.init_array))
    KEEP (*(EXCLUDE_FILE (*crtbegin.o *crtbegin?.o *crtend.o *crtend?.o ) .ctors))
  }
  .fini_array     :
  {
    KEEP (*(SORT_BY_INIT_PRIORITY(.fini_array.*) SORT_BY_INIT_PRIORITY(.dtors.*)))
    KEEP (*(.fini_array))
    KEEP (*(EXCLUDE_FILE (*crtbegin.o *crtbegin?.o *crtend.o *crtend?.o ) .dtors))
  }
  .ctors          :
  {
    /* gcc uses crtbegin.o to find the start of
       the constructors, so we make sure it is
       first.  Because this is a wildcard, it
       doesn't matter if the user does not
       actually link against crtbegin.o; the
       linker won't look for a file to match a
       wildcard.  The wildcard also means that it
       doesn't matter which directory crtbegin.o
       is in.  */
    KEEP (*crtbegin.o(.ctors))
    KEEP (*crtbegin?.o(.ctors))
    /* We don't want to include the .ctor section from
       the crtend.o file until after the sorted ctors.
       The .ctor section from the crtend file contains the
       end of ctors marker and it must be last */
    KEEP (*(EXCLUDE_FILE (*crtend.o *crtend?.o ) .ctors))
    KEEP (*(SORT(.ctors.*)))
    KEEP (*(.ctors))
  }
  .dtors          :
  {
    KEEP (*crtbegin.o(.dtors))
    KEEP (*crtbegin?.o(.dtors))
    KEEP (*(EXCLUDE_FILE (*crtend.o *crtend?.o ) .dtors))
    KEEP (*(SORT(.dtors.*)))
    KEEP (*(.dtors))
  }
  .jcr            : { KEEP (*(.jcr)) }
  .data.rel.ro : { *(.data.rel.ro.local* .gnu.linkonce.d.rel.ro.local.*) *(.data.rel.ro* .gnu.linkonce.d.rel.ro.*) }
  .dynamic        : { *(.dynamic) }
  .got            : { *(.got) *(.igot) }
  . = DATA_SEGMENT_RELRO_END (12, .);
  .got.plt        : { *(.got.plt)  *(.igot.plt) }
  .data           :
  {
    *(.data .data.* .gnu.linkonce.d.*)
    SORT(CONSTRUCTORS)
  }
  .data1          : { *(.data1) }
  _edata = .; PROVIDE (edata = .);
  __bss_start = .;
  .bss            :
  {
   *(.dynbss)
   /usr/lib/gcc/x86_64-linux-gnu/5/../../../i386-linux-gnu/crti.o(.bss .bss.* .gnu.linkonce.b.*)
   /usr/lib/gcc/x86_64-linux-gnu/5/32/crtbeginS.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/CareerBaseFrame.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/CareerBotFrame.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/CareerBox.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/CareerGame.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/CareerGameTasks.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/CareerMapFrame.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/CareerProfile.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/CareerProfileFrame.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/BackgroundMenuButton.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/BasePanel.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/BitmapButton.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/CDKeyEntryDialog.ordered.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/CreateMultiplayerGameBotPage.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/CreateMultiplayerGameDialog.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/CreateMultiplayerGameGameplayPage.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/CreateMultiplayerGameServerPage.ordered.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/CvarLatch.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/DemoEditDialog.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/DemoEventsDialog.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/DemoPlayerDialog.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/DemoPlayerFileDialog.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/DottedLabel.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/GameConsole.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/GameUI_Interface.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/ImageButton.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/labelslidercombo.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/LoadingDialog.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/LogoFile.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/ModInfo.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/MusicManager.ordered.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/RefreshSteamLogin.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/RunGameEngine.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/ScriptObject.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/Sys_Utils.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/Taskbar.ordered.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/TaskButton.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/TextEntryBox.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/VGuiSystemModuleLoader.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/BitmapImagePanel.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/CommandCheckButton.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/CvarNegateCheckButton.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/CvarSlider.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/CvarTextEntry.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/CvarToggleCheckButton.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/KeyToggleCheckButton.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/LabeledCommandComboBox.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/PanelListPanel.ordered.o(.bss)
   build/scout/GameUI/PanelListPanel.ordered.o(.bss._ZZN15CPanelListPanel30PanelMessageFunc_OnSliderMoved7InitVarEvE6bAdded)
   build/scout/GameUI/PanelListPanel.ordered.o(.bss._ZZN15CPanelListPanel10ChainToMapEvE7chained)
   build/scout/GameUI/PanelListPanel.ordered.o(.bss._ZGVZN5vgui29ScrollBar13GetMessageMapEvE6s_pMap)
   build/scout/GameUI/PanelListPanel.ordered.o(.bss._ZZN5vgui29ScrollBar13GetMessageMapEvE6s_pMap)
   build/scout/GameUI/PanelListPanel.ordered.o(.bss._ZGVZN15CPanelListPanel13GetMessageMapEvE6s_pMap)
   build/scout/GameUI/PanelListPanel.ordered.o(.bss._ZZN15CPanelListPanel13GetMessageMapEvE6s_pMap)
   build/scout/GameUI/vcontrolslistpanel.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/ContentControlDialog.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/GameConsoleDialog.ordered.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/HelpDialog.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/LoadGameDialog.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/MultiplayerAdvancedDialog.ordered.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/NewGameDialog.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/PlayerListDialog.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/SaveGameDialog.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/OptionsDialog.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/OptionsSubAdvanced.ordered.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/OptionsSubAudio.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/OptionsSubKeyboard.ordered.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/OptionsSubMouse.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/OptionsSubMultiplayer.ordered.o(.bss)
   build/scout/GameUI/OptionsSubMultiplayer.ordered.o(.bss._ZGVZNK10CUtlRBTreeI10CUtlSymbolsE5LinksEsE10s_Sentinel)
   build/scout/GameUI/OptionsSubMultiplayer.ordered.o(.bss._ZZN22COptionsSubMultiplayer36PanelMessageFunc_OnApplyButtonEnable7InitVarEvE6bAdded)
   build/scout/GameUI/OptionsSubMultiplayer.ordered.o(.bss._ZZN22COptionsSubMultiplayer30PanelMessageFunc_OnSliderMoved7InitVarEvE6bAdded)
   build/scout/GameUI/OptionsSubMultiplayer.ordered.o(.bss._ZZN22COptionsSubMultiplayer30PanelMessageFunc_OnTextChanged7InitVarEvE6bAdded)
   build/scout/GameUI/OptionsSubMultiplayer.ordered.o(.bss._ZGVZN22COptionsSubMultiplayer13GetMessageMapEvE6s_pMap)
   build/scout/GameUI/OptionsSubMultiplayer.ordered.o(.bss._ZZN22COptionsSubMultiplayer13GetMessageMapEvE6s_pMap)
   build/scout/GameUI/OptionsSubMultiplayer.ordered.o(.bss._ZZN22COptionsSubMultiplayer10ChainToMapEvE7chained)
   build/scout/GameUI/OptionsSubMultiplayer.ordered.o(.bss._ZGVZN5vgui210ImagePanel13GetMessageMapEvE6s_pMap)
   build/scout/GameUI/OptionsSubMultiplayer.ordered.o(.bss._ZZN5vgui210ImagePanel13GetMessageMapEvE6s_pMap)
   build/scout/GameUI/OptionsSubVideo.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/OptionsSubVoice.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/public/interface.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/public/checksum_md5.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/public/UtlBuffer.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/public/utlsymbol.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/common/BaseSystemModule.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/common/ObjectList.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/common/parsemsg.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/common/Random.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/game_shared/shared_util.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/game_shared/bot/bot_profile.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/HLTV/common/DirectorCmd.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/HLTV/common/byteorder.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/HLTV/common/BitBuffer.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/HLTV/common/common.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/CareerDefinitions.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/GameUI/CareerProfileButton.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/BitmapImagePanel.ordered.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/BuildGroup.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/Button.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/CheckButton.ordered.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/ComboBox.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/controls.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/EditablePanel.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/FocusNavGroup.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/Frame.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/Image.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/ImagePanel.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/Label.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/ListPanel.ordered.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/Menu.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/MenuButton.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/MenuItem.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/MessageBox.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/Panel.ordered.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/PanelHorizListPanel.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/ProgressBar.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/PropertyDialog.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/PropertyPage.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/PropertySheet.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/QueryBox.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/RadioButton.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/RichText.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/ScrollBar.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/ScrollBarSlider.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/SectionedListPanel.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/Slider.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/TestScriptController.ordered.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/TextEntry.ordered.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/TextImage.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/ToggleButton.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/Tooltip.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/URLLabel.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/public/characterset.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/public/filesystem_helpers.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/public/KeyValues.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/public/MemPool.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/AnimatingImagePanel.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/BuildModeDialog.ordered.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/Divider.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/HTML.ordered.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/ImageList.o(.bss .bss.* .gnu.linkonce.b.*)
   build/scout/vgui2/controls/PanelListPanel.o(.bss .bss.* .gnu.linkonce.b.*)
   *(.bss .bss.* .gnu.linkonce.b.*)
   *(COMMON)
   /* Align here to ensure that the .bss section occupies space up to
      _end.  Align after .bss to ensure correct alignment even if the
      .bss section disappears because there are no input sections.
      FIXME: Why do we need it? When there is no .bss section, we don't
      pad the .data section.  */
   . = ALIGN(. != 0 ? 32 / 8 : 1);
  }
  . = ALIGN(32 / 8);
  . = ALIGN(32 / 8);
  _end = .; PROVIDE (end = .);
  . = DATA_SEGMENT_END (.);
  /* Stabs debugging sections.  */
  .stab          0 : { *(.stab) }
  .stabstr       0 : { *(.stabstr) }
  .stab.excl     0 : { *(.stab.excl) }
  .stab.exclstr  0 : { *(.stab.exclstr) }
  .stab.index    0 : { *(.stab.index) }
  .stab.indexstr 0 : { *(.stab.indexstr) }
  .comment       0 : { *(.comment) }
  /* DWARF debug sections.
     Symbols in the DWARF debugging sections are relative to the beginning
     of the section so we begin them at 0.  */
  /* DWARF 1 */
  .debug          0 : { *(.debug) }
  .line           0 : { *(.line) }
  /* GNU DWARF 1 extensions */
  .debug_srcinfo  0 : { *(.debug_srcinfo) }
  .debug_sfnames  0 : { *(.debug_sfnames) }
  /* DWARF 1.1 and DWARF 2 */
  .debug_aranges  0 : { *(.debug_aranges) }
  .debug_pubnames 0 : { *(.debug_pubnames) }
  /* DWARF 2 */
  .debug_info     0 : { *(.debug_info .gnu.linkonce.wi.*) }
  .debug_abbrev   0 : { *(.debug_abbrev) }
  .debug_line     0 : { *(.debug_line) }
  .debug_frame    0 : { *(.debug_frame) }
  .debug_str      0 : { *(.debug_str) }
  .debug_loc      0 : { *(.debug_loc) }
  .debug_macinfo  0 : { *(.debug_macinfo) }
  /* SGI/MIPS DWARF 2 extensions */
  .debug_weaknames 0 : { *(.debug_weaknames) }
  .debug_funcnames 0 : { *(.debug_funcnames) }
  .debug_typenames 0 : { *(.debug_typenames) }
  .debug_varnames  0 : { *(.debug_varnames) }
  /* DWARF 3 */
  .debug_pubtypes 0 : { *(.debug_pubtypes) }
  .debug_ranges   0 : { *(.debug_ranges) }
  .gnu.attributes 0 : { KEEP (*(.gnu.attributes)) }
  /DISCARD/ : { *(.note.GNU-stack) *(.gnu_debuglink) *(.gnu.lto_*) }
}
