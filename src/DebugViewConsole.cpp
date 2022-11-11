#include "DebugViewConsole.h"
#include "imgui.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>          // toupper, isprint
#include <vector>
#include <string>


namespace console
{

typedef std::vector< std::string > StringVector;

static int   Stricmp(const char* str1, const char* str2) { int d; while ((d = toupper(*str2) - toupper(*str1)) == 0 && *str1) { str1++; str2++; } return d; }
static int   Strnicmp(const char* str1, const char* str2, int n) { int d = 0; while (n > 0 && (d = toupper(*str2) - toupper(*str1)) == 0 && *str1) { str1++; str2++; n--; } return d; }
static char* Strdup(const char *str) { size_t len = strlen(str) + 1; void* buff = malloc(len); return (char*)memcpy(buff, (const void*)str, len); }
static void  Strtrim(char* str) { char* str_end = str + strlen(str); while (str_end > str && str_end[-1] == ' ') str_end--; *str_end = 0; }

class TextEditCallbackInterface
{
public:
	virtual int     TextEditCallback(ImGuiTextEditCallbackData* data) = 0;
};

static int TextEditCallbackStub(ImGuiTextEditCallbackData* data) // In C++11 you are better off using lambdas for this sort of forwarding callbacks
{
	TextEditCallbackInterface* console = (TextEditCallbackInterface*)data->UserData;
	return console->TextEditCallback(data);
}


class DebugViewConsoleImpl : public DebugViewConsole, public TextEditCallbackInterface
{
public:
	DebugViewConsoleImpl(void)
	{
		ClearLog();
		memset(mInputBuffer, 0, sizeof(mInputBuffer));
		HistoryPos = -1;
		mCommands.push_back("HELP");
		mCommands.push_back("HISTORY");
		mCommands.push_back("CLEAR");
		mCommands.push_back("CLASSIFY");  // "classify" is here to provide an example of "C"+[tab] completing to "CL" and displaying matches.
		addLog("DebugView console");
	}

	virtual ~DebugViewConsoleImpl(void)
	{
		ClearLog();
		for (int i = 0; i < mHistory.Size; i++)
		{
			free(mHistory[i]);
		}
	}

	virtual void process(bool *showConsole) override final
	{
		Draw("DebugViewConsole",showConsole);
	}

	virtual void release(void) override final
	{
		delete this;
	}

	void    ClearLog()
	{
		for (int i = 0; i < mItems.Size; i++)
		{
			free(mItems[i]);
		}
		mItems.clear();
		mScrollToBottom = true;
	}

	virtual void    addLog(const char* fmt, ...) override final
	{
		char buf[1024];
		va_list args;
		va_start(args, fmt);
		vsnprintf(buf, IM_ARRAYSIZE(buf), fmt, args);
		buf[IM_ARRAYSIZE(buf) - 1] = 0;
		va_end(args);
		mItems.push_back(Strdup(buf));
		mScrollToBottom = true;
	}

	void    Draw(const char* title, bool* p_open)
	{
		ImGui::SetNextWindowSize(ImVec2(520, 600), ImGuiCond_FirstUseEver);
		if (!ImGui::Begin(title, p_open))
		{
			ImGui::End();
			return;
		}

		// As a specific feature guaranteed by the library, after calling Begin() the last Item represent the title bar. So e.g. IsItemHovered() will return true when hovering the title bar.
		// Here we create a context menu only available from the title bar.
		if (ImGui::BeginPopupContextItem())
		{
			if (ImGui::MenuItem("Close"))
				*p_open = false;
			ImGui::EndPopup();
		}

//		ImGui::TextWrapped("This example implements a console with basic coloring, completion and history. A more elaborate implementation may want to store entries along with extra data such as timestamp, emitter, etc.");
//		ImGui::TextWrapped("Enter 'HELP' for help, press TAB to use text completion.");

		// TODO: display items starting from the bottom

		if (ImGui::SmallButton("Clear")) 
		{ 
			ClearLog(); 
		} 
		ImGui::SameLine();
		bool copy_to_clipboard = ImGui::SmallButton("Copy"); 
		ImGui::SameLine();
		if (ImGui::SmallButton("Scroll to bottom"))
		{
			mScrollToBottom = true;
		}

		ImGui::Separator();

		ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, 0));
		static ImGuiTextFilter filter;
		filter.Draw("Filter (\"incl,-excl\") (\"error\")", 180);
		ImGui::PopStyleVar();
		ImGui::Separator();

		const float footer_height_to_reserve = ImGui::GetStyle().ItemSpacing.y + ImGui::GetFrameHeightWithSpacing(); // 1 separator, 1 input text
		ImGui::BeginChild("ScrollingRegion", ImVec2(0, -footer_height_to_reserve), false, ImGuiWindowFlags_HorizontalScrollbar); // Leave room for 1 separator + 1 InputText
		if (ImGui::BeginPopupContextWindow())
		{
			if (ImGui::Selectable("Clear")) ClearLog();
			ImGui::EndPopup();
		}

		// Display every line as a separate entry so we can change their color or add custom widgets. If you only want raw text you can use ImGui::TextUnformatted(log.begin(), log.end());
		// NB- if you have thousands of entries this approach may be too inefficient and may require user-side clipping to only process visible items.
		// You can seek and display only the lines that are visible using the ImGuiListClipper helper, if your elements are evenly spaced and you have cheap random access to the elements.
		// To use the clipper we could replace the 'for (int i = 0; i < mItems.Size; i++)' loop with:
		//     ImGuiListClipper clipper(mItems.Size);
		//     while (clipper.Step())
		//         for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; i++)
		// However, note that you can not use this code as is if a filter is active because it breaks the 'cheap random-access' property. We would need random-access on the post-filtered list.
		// A typical application wanting coarse clipping and filtering may want to pre-compute an array of indices that passed the filtering test, recomputing this array when user changes the filter,
		// and appending newly elements as they are inserted. This is left as a task to the user until we can manage to improve this example code!
		// If your items are of variable size you may want to implement code similar to what ImGuiListClipper does. Or split your data into fixed height items to allow random-seeking into your list.
		ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(4, 1)); // Tighten spacing
		if (copy_to_clipboard)
			ImGui::LogToClipboard();
		ImVec4 col_default_text = ImGui::GetStyleColorVec4(ImGuiCol_Text);
		for (int i = 0; i < mItems.Size; i++)
		{
			const char* item = mItems[i];
			if (!filter.PassFilter(item))
				continue;
			ImVec4 col = col_default_text;
			if (strstr(item, "[error]")) col = ImColor(1.0f, 0.4f, 0.4f, 1.0f);
			else if (strncmp(item, "# ", 2) == 0) col = ImColor(1.0f, 0.78f, 0.58f, 1.0f);
			ImGui::PushStyleColor(ImGuiCol_Text, col);
			ImGui::TextUnformatted(item);
			ImGui::PopStyleColor();
		}
		if (copy_to_clipboard)
			ImGui::LogFinish();
		if (mScrollToBottom)
			ImGui::SetScrollHere(1.0f);
		mScrollToBottom = false;
		ImGui::PopStyleVar();
		ImGui::EndChild();
		ImGui::Separator();

		// Command-line
		bool reclaim_focus = false;
		if (ImGui::InputText("Input", mInputBuffer, IM_ARRAYSIZE(mInputBuffer), ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_CallbackCompletion | ImGuiInputTextFlags_CallbackHistory, &TextEditCallbackStub, (void*)this))
		{
			Strtrim(mInputBuffer);
			if (mInputBuffer[0])
				ExecCommand(mInputBuffer);
			strcpy(mInputBuffer, "");
			reclaim_focus = true;
		}

		// Demonstrate keeping focus on the input box
		ImGui::SetItemDefaultFocus();
		if (reclaim_focus)
			ImGui::SetKeyboardFocusHere(-1); // Auto focus previous widget

		ImGui::End();
	}

	void    ExecCommand(const char* command_line)
	{
		addLog("# %s\n", command_line);

		// Insert into history. First find match and delete it so it can be pushed to the back. This isn't trying to be smart or optimal.
		HistoryPos = -1;
		for (int i = mHistory.Size - 1; i >= 0; i--)
		{
			if (Stricmp(mHistory[i], command_line) == 0)
			{
				free(mHistory[i]);
				mHistory.erase(mHistory.begin() + i);
				break;
			}
		}
		mHistory.push_back(Strdup(command_line));

		// Process command
		if (Stricmp(command_line, "CLEAR") == 0)
		{
			ClearLog();
		}
		else if (Stricmp(command_line, "HELP") == 0)
		{
			addLog("mCommands:");
			for (int i = 0; i < mCommands.Size; i++)
				addLog("- %s", mCommands[i]);
		}
		else if (Stricmp(command_line, "HISTORY") == 0)
		{
			int first = mHistory.Size - 10;
			for (int i = first > 0 ? first : 0; i < mHistory.Size; i++)
				addLog("%3d: %s\n", i, mHistory[i]);
		}
		else
		{
			mSendCommands.push_back(std::string(command_line));
		}
	}

	virtual int     TextEditCallback(ImGuiTextEditCallbackData* data) override final
	{
		//addLog("cursor: %d, selection: %d-%d", data->CursorPos, data->SelectionStart, data->SelectionEnd);
		switch (data->EventFlag)
		{
		case ImGuiInputTextFlags_CallbackCompletion:
		{
			// Example of TEXT COMPLETION

			// Locate beginning of current word
			const char* word_end = data->Buf + data->CursorPos;
			const char* word_start = word_end;
			while (word_start > data->Buf)
			{
				const char c = word_start[-1];
				if (c == ' ' || c == '\t' || c == ',' || c == ';')
					break;
				word_start--;
			}

			// Build a list of candidates
			ImVector<const char*> candidates;
			for (int i = 0; i < mCommands.Size; i++)
				if (Strnicmp(mCommands[i], word_start, (int)(word_end - word_start)) == 0)
					candidates.push_back(mCommands[i]);

			if (candidates.Size == 0)
			{
				// No match
				addLog("No match for \"%.*s\"!\n", (int)(word_end - word_start), word_start);
			}
			else if (candidates.Size == 1)
			{
				// Single match. Delete the beginning of the word and replace it entirely so we've got nice casing
				data->DeleteChars((int)(word_start - data->Buf), (int)(word_end - word_start));
				data->InsertChars(data->CursorPos, candidates[0]);
				data->InsertChars(data->CursorPos, " ");
			}
			else
			{
				// Multiple matches. Complete as much as we can, so inputing "C" will complete to "CL" and display "CLEAR" and "CLASSIFY"
				int match_len = (int)(word_end - word_start);
				for (;;)
				{
					int c = 0;
					bool all_candidates_matches = true;
					for (int i = 0; i < candidates.Size && all_candidates_matches; i++)
						if (i == 0)
							c = toupper(candidates[i][match_len]);
						else if (c == 0 || c != toupper(candidates[i][match_len]))
							all_candidates_matches = false;
					if (!all_candidates_matches)
						break;
					match_len++;
				}

				if (match_len > 0)
				{
					data->DeleteChars((int)(word_start - data->Buf), (int)(word_end - word_start));
					data->InsertChars(data->CursorPos, candidates[0], candidates[0] + match_len);
				}

				// List matches
				addLog("Possible matches:\n");
				for (int i = 0; i < candidates.Size; i++)
					addLog("- %s\n", candidates[i]);
			}

			break;
		}
		case ImGuiInputTextFlags_CallbackHistory:
		{
			// Example of HISTORY
			const int prev_history_pos = HistoryPos;
			if (data->EventKey == ImGuiKey_UpArrow)
			{
				if (HistoryPos == -1)
					HistoryPos = mHistory.Size - 1;
				else if (HistoryPos > 0)
					HistoryPos--;
			}
			else if (data->EventKey == ImGuiKey_DownArrow)
			{
				if (HistoryPos != -1)
					if (++HistoryPos >= mHistory.Size)
						HistoryPos = -1;
			}

			// A better implementation would preserve the data on the current input line along with cursor position.
			if (prev_history_pos != HistoryPos)
			{
				data->CursorPos = data->SelectionStart = data->SelectionEnd = data->BufTextLen = (int)snprintf(data->Buf, (size_t)data->BufSize, "%s", (HistoryPos >= 0) ? mHistory[HistoryPos] : "");
				data->BufDirty = true;
			}
		}
		}
		return 0;
	}

	virtual uint32_t getCommandCount(void) const override final
	{
		return uint32_t(mSendCommands.size());
	}

	virtual const char *getCommand(uint32_t index) const override final
	{
		const char *ret = nullptr;

		if (index < mSendCommands.size())
		{
			ret = mSendCommands[index].c_str();
		}

		return ret;
	}

	virtual void clearCommands(void) override final
	{
		mSendCommands.clear();
	}

	char                  mInputBuffer[256];
	ImVector<char*>       mItems;
	bool                  mScrollToBottom;
	ImVector<char*>       mHistory;
	int                   HistoryPos;    // -1: new line, 0..mHistory.Size-1 browsing history.
	ImVector<const char*> mCommands;
	StringVector			mSendCommands;
};

DebugViewConsole *DebugViewConsole::create(void)
{
	auto ret = new DebugViewConsoleImpl;
	return static_cast<DebugViewConsole *>(ret);
}


}