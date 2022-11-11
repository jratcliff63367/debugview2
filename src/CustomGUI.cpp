#include "CustomGUI.h"
#include "Timer.h"
#include "imgui.h"
#include "InParser.h"
#include "StringHelper.h"
#include "tinyfiledialogs.h"

#include <unordered_map>
#include <string>
#include <vector>
#include <assert.h>

#ifdef _MSC_VER
#pragma warning(disable:4100)
#endif


namespace customgui
{

class SendCommand
{
public:
	virtual void sendCommand(const char *fmt, ...) = 0;
	virtual void sendRemoteResource(const char *nameSpace, const char *fileName) = 0;
};

enum class CustomUICommand : uint32_t
{
	CUI_BEGIN_TAB,
	CUI_END_TAB,
	CUI_BEGIN_GROUP,
	CUI_END_GROUP,
	CUI_CHECKBOX,
	CUI_COLOR_PICKER,
	CUI_COMBO,
	CUI_BUTTON,
	CUI_EDIT_BOX,
	CUI_STATIC_TEXT,
	CUI_TEXT_BOX,
	CUI_SLIDER,
	CUI_SLIDER_INT,
	CUI_SLIDER_LINK_MIN_MAX,
	CUI_GUI_SET_VALUE,
	CUI_BEGIN_VERTICAL,
	CUI_END_VERTICAL,
	CUI_ALLOW_REGISTRY,
	CUI_FOLDER_SELECT_BUTTON,
	CUI_FILE_SELECT_BUTTON,
	CUI_FILE_TRANSFER_BUTTON,
	CUI_BEGIN_MENU,
	CUI_END_MENU,
	CUI_BEGIN_SUB_MENU,
	CUI_END_SUB_MENU,
	CUI_APPEND,
	CUI_APPEND_SEPERATOR,
	CUI_APPEND_CHECK_ITEM,
	CUI_APPEND_RADIO_ITEM,
	CUI_FILE_SELECT,
	CUI_FILE_TRANSFER,
	CUI_POPUP_MENU,
	CUI_BEGIN_POPUP_MENU,
	CUI_END_POPUP_MENU,
	CUI_COMBO_REFRESH,
	CUI_LAST
};

struct GuiCommand
{
	CustomUICommand	mId;
	const char		*mCommand;
};

typedef std::unordered_map< std::string, CustomUICommand > CustomUICommandMap;

static GuiCommand gCommands[] =
{
	{ CustomUICommand::CUI_BEGIN_TAB,			 "BeginTab" },
	{ CustomUICommand::CUI_END_TAB,				 "EndTab" },
	{ CustomUICommand::CUI_BEGIN_GROUP,			 "BeginGroup" },
	{ CustomUICommand::CUI_END_GROUP,			 "EndGroup" },
	{ CustomUICommand::CUI_CHECKBOX,			 "CheckBox" },
	{ CustomUICommand::CUI_COLOR_PICKER,		 "ColorPicker" },
	{ CustomUICommand::CUI_COMBO,				 "Combo" },
	{ CustomUICommand::CUI_BUTTON,				 "Button" },
	{ CustomUICommand::CUI_EDIT_BOX,			 "EditBox" },
	{ CustomUICommand::CUI_STATIC_TEXT,			 "StaticText" },
	{ CustomUICommand::CUI_TEXT_BOX,			 "TextBox" },
	{ CustomUICommand::CUI_SLIDER,				 "Slider" },
	{ CustomUICommand::CUI_SLIDER_INT,			 "SliderInt" },
	{ CustomUICommand::CUI_SLIDER_LINK_MIN_MAX,	 "SliderLinkMinMax" },
	{ CustomUICommand::CUI_GUI_SET_VALUE,		 "GuiSetValue" },
	{ CustomUICommand::CUI_BEGIN_VERTICAL,		 "BeginVertical" },
	{ CustomUICommand::CUI_END_VERTICAL,		 "EndVertical" },
	{ CustomUICommand::CUI_ALLOW_REGISTRY,		 "AllowRegistry" },
	{ CustomUICommand::CUI_FOLDER_SELECT_BUTTON, "FolderSelectButton" },
	{ CustomUICommand::CUI_FILE_SELECT_BUTTON,	 "FileSelectButton" },
	{ CustomUICommand::CUI_FILE_TRANSFER_BUTTON, "FileTransferButton" },
	{ CustomUICommand::CUI_BEGIN_MENU,			 "BeginMenu" },
	{ CustomUICommand::CUI_END_MENU,			 "EndMenu" },
	{ CustomUICommand::CUI_BEGIN_SUB_MENU,		 "BeginSubMenu" },
	{ CustomUICommand::CUI_END_SUB_MENU,		 "EndSubMenu" },
	{ CustomUICommand::CUI_APPEND,				 "Append" },
	{ CustomUICommand::CUI_APPEND_SEPERATOR,	 "AppendSeperator" },
	{ CustomUICommand::CUI_APPEND_CHECK_ITEM,	 "AppendCheckItem" },
	{ CustomUICommand::CUI_APPEND_RADIO_ITEM,	 "AppendRadioItem" },
	{ CustomUICommand::CUI_FILE_SELECT,			 "FileSelect" },
	{ CustomUICommand::CUI_FILE_TRANSFER,		 "FileTransfer" },
	{ CustomUICommand::CUI_POPUP_MENU,			 "PopupMenu" },
	{ CustomUICommand::CUI_BEGIN_POPUP_MENU,	 "BeginPopupMenu" },
	{ CustomUICommand::CUI_END_POPUP_MENU,		 "EndPopupMenu" },
	{ CustomUICommand::CUI_COMBO_REFRESH,		 "ComboRefresh" }
};

class ResourceRequest
{
public:
	ResourceRequest(void) {};
	ResourceRequest(const char *n, const char *f) : mNamespace(n), mFileRequest(f)
	{

	}
	std::string	mNamespace;
	std::string mFileRequest;
};

typedef std::vector< ResourceRequest > ResourceRequestVector;

class SaveSettings : public SendCommand
{
public:
	SaveSettings(const char *appName)
	{
		if (appName && strlen(appName))
		{
			char scratch[512];
			STRING_HELPER::stringFormat(scratch, 512, "%s.ini", appName);
			mFph = fopen(scratch, "wb");
		}
	}
	~SaveSettings(void)
	{
		if (mFph)
		{
			fclose(mFph);
		}
	}

	virtual void sendRemoteResource(const char *nameSpace, const char *fileName) override final
	{

	}

	virtual void sendCommand(const char *fmt, ...) override
	{
		if (!mFph) return;
		va_list         args;
		char            buffer[512];
		va_start(args, fmt);
		STRING_HELPER::stringFormatV(buffer, sizeof(buffer), fmt, args);
		uint32_t slen = uint32_t(strlen(buffer));
		if (slen )
		{
			fprintf(mFph, "%s\r\n", buffer);
			fflush(mFph);
		}
	}

	FILE	*mFph{ nullptr };
};

static bool hasSpace(const char *str)
{
	bool ret = false;

	while (*str)
	{
		if (*str == 32)
		{
			ret = true;
			break;
		}
		str++;
	}

	return ret;
}

// Base class for a widget of some type
class CustomCommand
{
public:
	CustomCommand(void) { };
	CustomCommand(CustomUICommand type, const char *id,const char *command) : mType(type), mId(std::string(id)), mCommand(std::string(command))
	{

	}

	virtual bool menuItem(SendCommand *sc) = 0;

	// Set the current value
	virtual void setValue(const char *value) = 0;

	// Get the current value
	virtual void getValue(SendCommand *sc) = 0;
	virtual void getCommand(SendCommand *sc) = 0;

	virtual void release(void) = 0;

	const char *getQuotedString(const char *str)
	{
		if (hasSpace(str))
		{
			char scratch[512];
			STRING_HELPER::stringFormat(scratch, 512, "\"%s\"", str);
			mQuotedString = std::string(scratch);
			str = mQuotedString.c_str();
		}
		return str;
	}

	CustomUICommand	mType;				// Type of custom command
	std::string		mId;				// unique ID for this custom command
	std::string		mCommand;
	std::string		mQuotedString;

protected:
	virtual ~CustomCommand() {}
};

typedef std::unordered_map< std::string, CustomCommand * > CustomCommandMap;
typedef std::vector< CustomCommand * > CustomCommandVector;

class CustomGroup : public CustomCommand
{
public:
	CustomGroup(const char *id) : CustomCommand(CustomUICommand::CUI_BEGIN_GROUP, id, id)
	{
	}

	virtual ~CustomGroup(void)
	{
		for (auto &i : mCustomCommands)
		{
			i->release();
		}
	}

	virtual bool menuItem(SendCommand *sc) override final
	{
		if (ImGui::BeginMenu(mId.c_str(), true))
		{
			for (auto &i : mCustomCommands)
			{
				i->menuItem(sc);
			}
			ImGui::EndMenu();
		}

		return false;
	}


	// Set the current value
	virtual void setValue(const char *value) override final
	{
	}

	virtual void getValue(SendCommand *sc) override final
	{

	}

	virtual void getCommand(SendCommand *sc) override final
	{

	}

	virtual void release(void) override final
	{
		delete this;
	}

	void addCustomCommand(CustomCommand *cc)
	{
		mCustomCommands.push_back(cc);
	}


	bool				mEnabled{ false };
	CustomCommandVector	mCustomCommands;	// Children
};

class CustomColorPicker : public CustomCommand
{
public:
	CustomColorPicker(const char *id, const char *command, uint32_t defaultColor) : CustomCommand(CustomUICommand::CUI_COLOR_PICKER, id, command), mColor(defaultColor)
	{

	}

	virtual bool menuItem(SendCommand *sc) override final
	{
		uint32_t beforeColor = mColor;
		ImVec4 color = getColor();
		ImGui::ColorEdit3(mId.c_str(), (float*)&color); // Edit 3 floats representing a color
		setColor(color);
		if (mColor != beforeColor && sc)
		{
			getCommand(sc);
		}
		return false;
	}


	virtual void getCommand(SendCommand *sc) override final
	{
		sc->sendCommand("%s %08X", mCommand.c_str(), mColor);
	}

	ImVec4 getColor(void)
	{
		ImVec4 color;

		uint32_t red = (mColor >> 16) & 0xFF;
		uint32_t green = (mColor >> 8) & 0xFF;
		uint32_t blue = (mColor) & 0xFF;
		color.x = float(red) / 255.0f;
		color.y = float(green) / 255.0f;
		color.z = float(blue) / 255.0f;

		return color;
	}

	void setColor(const ImVec4 &color)
	{
		uint32_t red = uint32_t(color.x*255.0f);
		uint32_t green = uint32_t(color.y*255.0f);
		uint32_t blue = uint32_t(color.z*255.0f);
		mColor = (red << 16) | (green << 8) | blue;
	}

	// Set the current value
	virtual void setValue(const char *value) override final
	{
		mColor = STRING_HELPER::getHEX4(value, nullptr);
	}

	virtual void getValue(SendCommand *sc)
	{
		if (sc)
		{
			sc->sendCommand("GuiSetValue %s %08X", getQuotedString(mCommand.c_str()), mColor);
		}
	}

	virtual void release(void) override final
	{
		delete this;
	}

	uint32_t	mColor{ 0 };
};

class CustomSliderFloat : public CustomCommand
{
public:
	CustomSliderFloat(const char *id, const char *command, float defaultValue,float minValue,float maxValue) : CustomCommand(CustomUICommand::CUI_SLIDER, id, command), mValue(defaultValue), mMinValue(minValue), mMaxValue(maxValue)
	{

	}

	virtual bool menuItem(SendCommand *sc) override final
	{
		float oldValue = mValue;
		ImGui::DragFloat(mId.c_str(), &mValue, (mMaxValue - mMinValue) / 1000.0f, mMinValue, mMaxValue, "%.3f"); // Not exposing zero here so user doesn't "lose" the UI (zero alpha clips all widgets). But application code could have a toggle to switch between zero and non-zero.
		if (oldValue != mValue && sc)
		{
			getCommand(sc);
		}
		return false;
	}



	virtual void getCommand(SendCommand *sc) override final
	{
		sc->sendCommand("%s %f", mCommand.c_str(), mValue);
	}

	// Set the current value
	virtual void setValue(const char *value) override final
	{
		mValue = float(atof(value));
	}

	virtual void getValue(SendCommand *sc)
	{
		if (sc)
		{
			sc->sendCommand("GuiSetValue %s %f", getQuotedString(mCommand.c_str()), mValue);
		}
	}

	virtual void release(void) override final
	{
		delete this;
	}

	float		mValue{ 0 };
	float		mMinValue{ -1000 };
	float		mMaxValue{ 1000 };
};

class CustomSliderInt : public CustomCommand
{
public:
	CustomSliderInt(const char *id, const char *command, int32_t defaultValue, int32_t minValue, int32_t maxValue) : CustomCommand(CustomUICommand::CUI_SLIDER_INT, id, command), mValue(defaultValue), mMinValue(minValue), mMaxValue(maxValue)
	{

	}

	virtual bool menuItem(SendCommand *sc) override final
	{
		int32_t oldValue = mValue;
		ImGui::DragInt(mId.c_str(), &mValue, float(mMaxValue - mMinValue) / 1000.0f, mMinValue, mMaxValue); // Not exposing zero here so user doesn't "lose" the UI (zero alpha clips all widgets). But application code could have a toggle to switch between zero and non-zero.
		if (oldValue != mValue && sc)
		{
			getCommand(sc);
		}
		return false;
	}


	virtual void getCommand(SendCommand *sc) override final
	{
		sc->sendCommand("%s %d", mCommand.c_str(), mValue);
	}

	// Set the current value
	virtual void setValue(const char *value) override final
	{
		mValue = (int32_t)atoi(value);
	}

	virtual void getValue(SendCommand *sc)
	{
		if (sc)
		{
			sc->sendCommand("GuiSetValue %s %d", getQuotedString(mCommand.c_str()), mValue);
		}
	}

	virtual void release(void) override final
	{
		delete this;
	}

	int32_t		mValue{ 0 };
	int32_t		mMinValue{ -1000 };
	int32_t		mMaxValue{ 1000 };
};

class CustomButton : public CustomCommand
{
public:
	CustomButton(const char *id, const char *command,CustomUICommand buttonType,uint32_t argc,const char **argv) : CustomCommand(CustomUICommand::CUI_BUTTON, id, command), mButtonType(buttonType)
	{
		if (argc)
		{
			mPrompt = std::string(argv[0]);
			if (argc >= 2)
			{
				mFileTypes = std::string(argv[1]);
			}
		}
	}

	virtual bool menuItem(SendCommand *sc) override final
	{
		if (ImGui::Button(mId.c_str()))
		{
			const char *postFix = getPostfix();
			if (mButtonType == CustomUICommand::CUI_FILE_TRANSFER_BUTTON)
			{
				if (postFix)
				{
					sc->sendRemoteResource(mCommand.c_str(), postFix);
				}
			}
			else
			{
				if (postFix)
				{
					sc->sendCommand("%s \"%s\"", mCommand.c_str(), postFix);
				}
				else
				{
					sc->sendCommand("%s", mCommand.c_str());
				}
			}
		}
		return false;
	}



	virtual void getCommand(SendCommand *sc) override final
	{
	}


	// Set the current value
	virtual void setValue(const char *value) override final
	{
		if (value)
		{
			mLastPath = std::string(value);
		}
	}

	virtual void getValue(SendCommand *sc)
	{
		if (!mLastPath.empty()  )
		{
			sc->sendCommand("GuiSetValue %s \"%s\"", mCommand.c_str(), mLastPath.c_str());
		}
	}

	virtual void release(void) override final
	{
		delete this;
	}

	const char * getLastPath(void) const
	{
		const char * ret = nullptr;

		if (!mLastPath.empty())
		{
			ret = mLastPath.c_str();
		}

		return ret;
	}

	const char *getPrompt(void)
	{
		const char *ret = "Select File";
		if (!mPrompt.empty())
		{
			ret = mPrompt.c_str();
		}
		return ret;
	}

	const char *getPostfix(void)
	{
		const char *ret = nullptr;

		switch (mButtonType)
		{
		case CustomUICommand::CUI_FOLDER_SELECT_BUTTON:
			{
				const char *selected = tinyfd_selectFolderDialog(getPrompt(),getLastPath());
				if (selected)
				{
					mPostFix = std::string(selected);
					ret = mPostFix.c_str();
					mLastPath = mPostFix;
				}
			}
			break;
		case CustomUICommand::CUI_FILE_SELECT_BUTTON:
		case CustomUICommand::CUI_FILE_TRANSFER_BUTTON:
		{
			uint32_t fileTypeCount = 0;
#define MAX_FILE_TYPE 32
			const char *fileTypes[MAX_FILE_TYPE];
			char scratch[1024];
			if (!mFileTypes.empty())
			{
				strncpy(scratch, mFileTypes.c_str(), 1024);
				fileTypes[0] = scratch;
				fileTypeCount = 0;
				char *scan = scratch;
				while (*scan)
				{
					if (*scan == ';')
					{
						*scan = 0;
						scan++;
						fileTypes[fileTypeCount] = scan;
						fileTypeCount++;
						if (fileTypeCount == MAX_FILE_TYPE)
							break;
					}
					else
					{
						scan++;
					}
				}
			}
			const char *selected = tinyfd_openFileDialog(getPrompt(), getLastPath(), fileTypeCount, fileTypes, nullptr, 0);
			if (selected)
			{
				mPostFix = std::string(selected);
				mLastPath = mPostFix;
				ret = mPostFix.c_str();
			}
		}
		break;
		default:
			break;
		}

		return ret;
	}

	std::string			mLastPath;
	std::string			mPrompt;
	std::string			mFileTypes;
	std::string			mPostFix;
	CustomUICommand		mButtonType;
};

class CustomCheckbox : public CustomCommand
{
public:
	CustomCheckbox(const char *id, const char *command, bool defaultValue) : CustomCommand(CustomUICommand::CUI_BEGIN_GROUP, id, command), mValue(defaultValue)
	{
	}

	virtual bool menuItem(SendCommand *sc) override final
	{
		bool value = mValue;
		ImGui::Checkbox(mId.c_str(), &mValue);
		if (value != mValue && sc)
		{
			getCommand(sc);
		}
		return mValue;
	}


	virtual void getCommand(SendCommand *sc) override final
	{
		sc->sendCommand("%s %s", mCommand.c_str(), mValue ? "true" : "false");
	}


	// Set the current value
	virtual void setValue(const char *value) override final
	{
		bool isTrueFalse;
		mValue = STRING_HELPER::isTrue(value, isTrueFalse);
	}

	virtual void getValue(SendCommand *sc) override final
	{
		if (sc)
		{
			sc->sendCommand("GuiSetValue %s %s", getQuotedString(mCommand.c_str()), mValue ? "true" : "false");
		}
	}

	virtual void release(void) override final
	{
		delete this;
	}

	bool		mValue{ false };
};

typedef std::vector< std::string > StringVector;
typedef std::vector< const char * > ConstCharVector;

class CustomCombo : public CustomCommand
{
public:
	CustomCombo(const char *id, const char *command,uint32_t choiceCount,const char **choices) : CustomCommand(CustomUICommand::CUI_COMBO, id, command)
	{
		const char *value = nullptr;

		for (uint32_t i = 0; i < choiceCount; i++)
		{
			bool found = false;
			for (size_t j = 0; j < mChoices.size(); j++)
			{
				if (std::string(choices[i]) == mChoices[j])
				{
					value = choices[i];
					found = true;
					break;
				}
			}
			if (!found)
			{
				mChoices.push_back(std::string(choices[i]));
			}
		}
		for (size_t i=0; i<mChoices.size(); i++)
		{
			const char *ptr = mChoices[i].c_str();
			mChoiceArray.push_back(ptr);
		}
		if (value)
		{
			setValue(value);
		}
	}

	virtual bool menuItem(SendCommand *sc) override final
	{
		if (ImGui::Combo(mId.c_str(), &mCurrentChoice, &mChoiceArray[0], int(mChoiceArray.size())))
		{
			if (sc)
			{
				getCommand(sc);
			}
		}
		return false;
	}



	virtual void getCommand(SendCommand *sc) override final
	{
		sc->sendCommand("%s %s", mCommand.c_str(), mChoiceArray[mCurrentChoice]);
	}


	// Set the current value
	virtual void setValue(const char *value) override final
	{
		for (size_t i = 0; i < mChoices.size(); i++)
		{
			if (mChoices[i] == std::string(value))
			{
				mCurrentChoice = int(i);
				break;
			}
		}
	}

	virtual void getValue(SendCommand *sc)
	{
		if (sc)
		{
			sc->sendCommand("GuiSetValue %s %s", getQuotedString(mCommand.c_str()), mChoices[mCurrentChoice].c_str());
		}
	}

	virtual void release(void) override final
	{
		delete this;
	}

	int				mCurrentChoice{ 0 };
	ConstCharVector	mChoiceArray;
	StringVector	mChoices;
};


class CustomTab : public CustomCommand
{
public:
	CustomTab(const char *id) : CustomCommand(CustomUICommand::CUI_BEGIN_TAB,id,id)
	{
	}

	virtual bool menuItem(SendCommand *sc) override final
	{
		if (ImGui::BeginMenu(mId.c_str(), true))
		{
			for (auto &i : mCustomCommands)
			{
				i->menuItem(sc);
			}
			ImGui::EndMenu();
		}

		return mActive;
	}


	bool isActive(void) const
	{
		return mActive;
	}

	// Set the current value
	virtual void setValue(const char *value) override final
	{
		bool isTrueFalse;
		mActive = STRING_HELPER::isTrue(value, isTrueFalse);
	}

	virtual void getValue(SendCommand *sc) override final
	{
		if (sc)
		{
			sc->sendCommand("GuiSetValue %s %s", getQuotedString(mCommand.c_str()), mActive ? "true" : "false");
		}
	}

	virtual void getCommand(SendCommand *sc) override final
	{

	}


	virtual void release(void) override final
	{
		delete this;
	}

	CustomGroup * beginGroup(const char *id)
	{
		mCurrentGroup = new CustomGroup(id);
		mCustomCommands.push_back(mCurrentGroup);
		return mCurrentGroup;
	}

	void endGroup(void)
	{
		mCurrentGroup = nullptr;
	}

	CustomButton *addButton(const char *id, const char *command,CustomUICommand cui,uint32_t argc,const char **argv)
	{
		CustomButton *cc = new CustomButton(id, command,cui,argc,argv);
		add(cc);
		return cc;
	}

	CustomCombo *addCombo(const char *id, const char *command, uint32_t choiceCount, const char **choices)
	{
		CustomCombo *cc = new CustomCombo(id, command, choiceCount, choices);
		add(cc);
		return cc;
	}

	CustomSliderFloat *addSliderFloat(const char *id, const char *command, float defaultValue, float minValue, float maxValue)
	{
		CustomSliderFloat *cc = new CustomSliderFloat(id, command, defaultValue, minValue, maxValue);
		add(cc);
		return cc;
	}

	CustomSliderInt *addSliderInt(const char *id, const char *command, int32_t defaultValue, int32_t minValue, int32_t maxValue)
	{
		CustomSliderInt *cc = new CustomSliderInt(id, command, defaultValue, minValue, maxValue);
		add(cc);
		return cc;
	}


	void add(CustomCommand *cc)
	{
		if (mCurrentGroup)
		{
			mCurrentGroup->addCustomCommand(cc);
		}
		else
		{
			mCustomCommands.push_back(cc);
		}
	}

	CustomCheckbox *addCheckbox(const char *id, const char *command, bool defaultValue)
	{
		CustomCheckbox *cc = new CustomCheckbox(id, command, defaultValue);
		add(cc);
		return cc;
	}

	CustomColorPicker *addColorPicker(const char *id, const char *command, uint32_t defaultValue)
	{
		CustomColorPicker *cc = new CustomColorPicker(id, command, defaultValue);
		add(cc);
		return cc;
	}

	bool				mActive{ false };
	CustomGroup			*mCurrentGroup{ nullptr };
	CustomCommandVector	mCustomCommands;	// Children
};

typedef std::vector< CustomTab * > CustomTabVector;

class CustomCommandMenu
{
public:

};

class CustomGUIImpl : public CustomGUI, public IN_PARSER::InPlaceParserInterface, public SendCommand
{
public:
	CustomGUIImpl(void)
	{
		mIPP.DefaultSymbols();
		// Initialize the command lookup table
		for (auto &i : gCommands)
		{
			mCommands[std::string(i.mCommand)] = i.mId;
		}
	}
	virtual ~CustomGUIImpl(void)
	{
		reset();
	}

	void reset(void)
	{
		for (auto &i : mTabs)
		{
			i->release();
		}
		mTabs.clear();
		mCommands.clear();
	}

	virtual void processMenuBar(void) override final
	{
		if (mTabs.empty()) return;
		mInMenus = ImGui::BeginMenu(mAppName.c_str());
		if ( mInMenus )
		{
			for (auto &i : mTabs)
			{
				i->menuItem(this);
			}
			ImGui::EndMenu();
		}
	}

	// Render/display custom GUI
	virtual void 	process(bool isZup) override final
	{
		if (mHaveLastCommand)
		{
			double dtime = mLastCommand.peekElapsedSeconds();
			if (dtime >= 0.1f)
			{
				if (mFirstTimeLoad)
				{
					mFirstTimeLoad = false;
					loadSettings(); // once all of the settings have been loaded..we need to transmit their current state
					for (auto &i : mCustomCommands)
					{
						CustomCommand *cc = i.second;
						cc->getCommand(this);
					}
					this->sendCommand("UseZup %s", isZup ? "true" : "false");
				}
				else
				{
					saveSettings();
				}
				mHaveLastCommand = false;
			}
		}
	}

	virtual bool	processCommand(uint32_t argc, const char **argv) override final
	{
		bool ret = false;

		if (argc)
		{
			const char *cmd = argv[0];
			CustomUICommand cui = getCommand(cmd);
			if (cui != CustomUICommand::CUI_LAST)
			{
				mLastCommand.getElapsedSeconds();
				mHaveLastCommand = true;
				ret = true;		// We processed the command
				const char *value = "";
				if (argc == 2)
				{
					value = argv[1];
				}
				bool isTrueFalse;
				switch (cui)
				{
					case CustomUICommand::CUI_GUI_SET_VALUE:
						if (argc == 3)
						{
							const char *id = argv[1];
							const char *setvalue = argv[2];
							const auto &found = mCustomCommands.find(std::string(id));
							if (found != mCustomCommands.end())
							{
								CustomCommand *cc = (*found).second;
								cc->setValue(setvalue);
							}
						}
						break;
					case CustomUICommand::CUI_BEGIN_MENU:
						printf("TODO:CUI_BEGIN_MENU\r\n");
						break;
					case CustomUICommand::CUI_END_MENU:
						printf("TODO:CUI_END_MENU\r\n");
						break;
					case CustomUICommand::CUI_APPEND:
						printf("TODO:CUI_APPEND\r\n");
						break;
					case CustomUICommand::CUI_APPEND_CHECK_ITEM:
						printf("TODO:CUI_APPEND_CHECK_ITEM\r\n");
						break;
					case CustomUICommand::CUI_APPEND_RADIO_ITEM:
						printf("TODO:CUI_APPEND_RADIO_ITEM\r\n");
						break;
					case CustomUICommand::CUI_APPEND_SEPERATOR:
						printf("TODO:CUI_APPEND_SEPERATOR\r\n");
						break;
					case CustomUICommand::CUI_BEGIN_SUB_MENU:
						printf("TODO:CUI_BEGIN_SUB_MENU\r\n");
						break;
					case CustomUICommand::CUI_END_SUB_MENU:
						printf("TODO:CUI_END_SUB_MENU\r\n");
						break;
					case CustomUICommand::CUI_EDIT_BOX:
						printf("TODO:CUI_EDIT_BOX\r\n");
						break;
					case CustomUICommand::CUI_TEXT_BOX:
						printf("TODO:CUI_EDIT_BOX\r\n");
						break;
					case CustomUICommand::CUI_FILE_TRANSFER_BUTTON:
					case CustomUICommand::CUI_FILE_SELECT_BUTTON:
					case CustomUICommand::CUI_BUTTON:
					case CustomUICommand::CUI_FOLDER_SELECT_BUTTON:
						if (argc >= 3)
						{
							const char *id = argv[1];
							const char *command = argv[2];
							if (uniqueCommand(command) && mCurrentTab)
							{
								CustomCommand *cc = mCurrentTab->addButton(id, command, cui, argc-3, &argv[3]);
								if (cc)
								{
									mCustomCommands[std::string(command)] = cc;
								}
							}
						}
						break;
					case CustomUICommand::CUI_SLIDER_LINK_MIN_MAX:
					case CustomUICommand::CUI_SLIDER:
						if (argc == 6)
						{
							const char *id = argv[1];
							float defaultValue = float(atof(argv[2]));
							float minValue = float(atof(argv[3]));
							float maxValue = float(atof(argv[4]));
							const char *command = argv[5];
							if (uniqueCommand(command) && mCurrentTab)
							{
								CustomCommand *cc = mCurrentTab->addSliderFloat(id, command, defaultValue, minValue, maxValue);
								if (cc)
								{
									mCustomCommands[std::string(command)] = cc;
								}
							}
						}
						break;
	 				case CustomUICommand::CUI_COMBO:
						if (argc >= 4)
						{
							const char *id = argv[1];
							const char *command = argv[2];
							if (uniqueCommand(command) && mCurrentTab)
							{
								CustomCommand *cc = mCurrentTab->addCombo(id, command, argc - 3, &argv[3]);
								if (cc)
								{
									mCustomCommands[std::string(command)] = cc;
								}
							}
						}
	 					break;
					case CustomUICommand::CUI_SLIDER_INT:
						if (argc == 6)
						{
							const char *id = argv[1];
							int32_t defaultValue = atoi(argv[2]);
							int32_t minValue = atoi(argv[3]);
							int32_t maxValue = atoi(argv[4]);
							const char *command = argv[5];
							if (uniqueCommand(command) && mCurrentTab)
							{
								CustomCommand *cc = mCurrentTab->addSliderInt(id, command, defaultValue, minValue, maxValue);
								if (cc)
								{
									mCustomCommands[std::string(command)] = cc;
								}
							}
						}
						break;
					case CustomUICommand::CUI_COLOR_PICKER:
						if (argc == 4)
						{
							const char *id = argv[1];
							const char *command = argv[2];
							uint32_t defaultColor = STRING_HELPER::getHEX4(argv[3], nullptr);
							if (uniqueCommand(command) && mCurrentTab)
							{
								CustomCommand *cc = mCurrentTab->addColorPicker(id, command, defaultColor);
								if (cc)
								{
									mCustomCommands[std::string(command)] = cc;
								}
							}
						}
						break;
					case CustomUICommand::CUI_CHECKBOX:
						if (argc >= 3)
						{
							const char *id = argv[1];
							const char *command = nullptr;
							bool defaultValue = false;
							if (argc == 4)
							{
								defaultValue = STRING_HELPER::isTrue(argv[2], isTrueFalse);
								command = argv[3];
							}
							else
							{
								command = argv[2];
							}
							if (uniqueCommand(command) && mCurrentTab)
							{
								CustomCommand *cc = mCurrentTab->addCheckbox(id,command, defaultValue);
								if (cc)
								{
									mCustomCommands[std::string(command)] = cc;
								}
							}
						}
						break;
					case CustomUICommand::CUI_BEGIN_GROUP:
						if (uniqueCommand(value) && mCurrentTab )
						{
							CustomCommand *cc = mCurrentTab->beginGroup(value);
							if (cc)
							{
								mCustomCommands[std::string(value)] = cc;
							}
						}
						break;
					case CustomUICommand::CUI_END_GROUP:
						if (mCurrentTab)
						{
							mCurrentTab->endGroup();
						}
						break;
					case CustomUICommand::CUI_ALLOW_REGISTRY:
						mAllowRegistry = STRING_HELPER::isTrue(value, isTrueFalse);
						break;
					case CustomUICommand::CUI_BEGIN_TAB:
						if (argc == 2)
						{
							const char *id = argv[1];
							if (uniqueCommand(id))
							{
								mCurrentTab = new CustomTab(id);
								addCustomCommand(mCurrentTab, id);
								mTabs.push_back(mCurrentTab);
							}
						}
						break;
					case CustomUICommand::CUI_END_TAB:
						mCurrentTab = nullptr;
						break;
					default:
						assert(0); // note yet supported
						break;
				}
			}
		}

		return ret;
	}

	virtual void 	release(void) override final
	{
		delete this;
	}

	// Look up a  command by name
	CustomUICommand getCommand(const char *name) const
	{
		CustomUICommand ret = CustomUICommand::CUI_LAST;

		const auto &found = mCommands.find(std::string(name));
		if (found != mCommands.end())
		{
			ret = (*found).second;
		}

		return ret;
	}

	bool addCustomCommand(CustomCommand *cc, const char *command)
	{
		bool ret = false;

		if (uniqueCommand(command))
		{
			mCustomCommands[std::string(command)] = cc;
			ret = true;
		}

		return ret;
	}

	bool uniqueCommand(const char *id) const 
	{
		bool ret = true;

		const auto &found = mCustomCommands.find(std::string(id));
		if (found != mCustomCommands.end())
		{
			ret = false;
		}

		return ret;
	}

	virtual bool	processCommand(const char *fmt, ...) override final
	{
		mProcessed = false;

		va_list         args;
		char            buffer[512];
		va_start(args, fmt);
		STRING_HELPER::stringFormatV(buffer, sizeof(buffer), fmt, args);
		uint32_t slen = uint32_t(strlen(buffer));
		if (slen)
		{
			mIPP.SetSourceData(buffer, slen);
			preParseLine(0, buffer);
			mIPP.Parse(this);
		}
		va_end(args);

		return mProcessed;
	}

	virtual int32_t ParseLine(uint32_t lineno, uint32_t argc, const char **argv) override final  // return TRUE to continue parsing, return FALSE to abort parsing process
	{
		bool consumed = processCommand(argc, argv);
		if (consumed)
		{
			mProcessed = true;
		}
		return 1;
	}

	// Parse the contents of this file of GUI commands
	virtual void	processFile(const char *file) override final
	{
		mIPP.SetFile(file);
		mIPP.Parse(this);
	}

	virtual void	processData(const void *mem, uint32_t dlen) override final
	{
		char *data = (char *)malloc(dlen + 1);
		memcpy(data, mem, dlen);
		data[dlen] = 0;
		mIPP.SetSourceData(data, dlen);
		mIPP.Parse(this);
		free(data);
	}

	void loadSettings(void)
	{
		char scratch[512];
		STRING_HELPER::stringFormat(scratch, 512, "%s.ini", mAppName.c_str());
		processFile(scratch);
	}

	void saveSettings(void)
	{
		if (!mFirstTimeLoad)
		{
			printf("Save settings.\r\n");
			SaveSettings ss(mAppName.c_str());
			for (auto &i : mCustomCommands)
			{
				i.second->getValue(&ss);
			}
		}
	}

	virtual void setAppName(const char *appName) override final
	{
		if (appName && strcmp(appName, mAppName.c_str()) != 0)
		{
			mAppName = std::string(appName);
			mHaveLastCommand = true;
			mFirstTimeLoad = true;
			mLastCommand.getElapsedSeconds();
		}
	}

	virtual void sendCommand(const char *fmt, ...) override final
	{
		va_list         args;
		char            buffer[512];
		va_start(args, fmt);
		STRING_HELPER::stringFormatV(buffer, sizeof(buffer), fmt, args);
		uint32_t slen = uint32_t(strlen(buffer));
		if (slen)
		{
			mHaveLastCommand = true;
			mLastCommand.getElapsedSeconds(); // reset the timer to save
			mPendingCommands.push_back(std::string(buffer));
		}
	}

	virtual uint32_t getPendingCommandCount(void) const override final
	{
		return uint32_t(mPendingCommands.size());
	}

	virtual const char *getPendingCommand(uint32_t index) const override final
	{
		const char *ret = nullptr;

		if (index < mPendingCommands.size())
		{
			ret = mPendingCommands[index].c_str();
		}

		return ret;
	}

	virtual void clearPendingCommands(void) override final
	{
		mPendingCommands.clear();
	}

	// returns true if we are actively in the menu system
	virtual bool inMenus(void) const override final
	{
		return mInMenus;
	}

	virtual uint32_t getResourceRequestCount(void) const override final
	{
		return uint32_t(mResourceRequests.size());
	}

	virtual bool	getResourceRequest(uint32_t index, const char *&nameSpace, const char *&fileName) const override final
	{
		bool ret = false;

		if (index < mResourceRequests.size())
		{
			const ResourceRequest &rr = mResourceRequests[index];
			nameSpace = rr.mNamespace.c_str();
			fileName = rr.mFileRequest.c_str();
			ret = true;
		}

		return ret;
	}

	virtual void	clearResourceRequests(void) override final
	{
		mResourceRequests.clear();
	}

	virtual void sendRemoteResource(const char *nameSpace, const char *fileName) override final
	{
		ResourceRequest rr(nameSpace, fileName);
		mResourceRequests.push_back(rr);
	}

	bool						mInMenus{ false };
	StringVector				mPendingCommands;
	std::string					mAppName;
	bool						mProcessed{ false };
	CustomTab					*mCurrentTab{ nullptr };
	CustomCommandMap			mCustomCommands;	// custom commands
	CustomUICommandMap			mCommands;
	CustomTabVector				mTabs;		// all of the tabs currently defined
	IN_PARSER::InPlaceParser	mIPP;
	bool						mAllowRegistry{ true };

	bool						mFirstTimeLoad{ false };
	bool						mHaveLastCommand{ false };
	timer::Timer				mLastCommand;
	ResourceRequestVector		mResourceRequests;
};

CustomGUI *CustomGUI::create(void)
{
	auto ret = new CustomGUIImpl;
	return static_cast<CustomGUI *>(ret);
}


}

