#ifdef _MSC_VER
#pragma warning(disable:4201 4267 4100 4244 4101 4701)
#endif

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <stb_image.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <learnopengl/filesystem.h>
#include <learnopengl/shader.h>

#include <iostream>

#include "Platform.h"
#include "NvMath.h"

#include "imgui.h"
#include "imgui_impl_glfw_gl3.h"
#include "DebugView.h"
#include "NvRenderDebug.h"
#include "SimpleCamera.h"
#include "RenderOptions.h"
#include "StringHelper.h"
#include "tinyfiledialogs.h"

#include <vector>

#define ENABLE_LINES 1

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void processInput(GLFWwindow *window);
void renderScene(const Shader &shader);

#if ENABLE_LINES
void renderLines(const Shader &shader);
#endif

void renderQuad();

// settings
static int32_t SCR_WIDTH = 1024;
static int32_t SCR_HEIGHT = 768;

// camera
simplecamera::SimpleCamera *gCamera{ nullptr };

float lastX = (float)SCR_WIDTH / 2.0;
float lastY = (float)SCR_HEIGHT / 2.0;
bool firstMouse = true;

static debugview::DebugView	*gDebugView = nullptr;
static renderoptions::RenderOptions *gRenderOptions = nullptr;

// timing
float deltaTime = 0.0f;
float lastFrame = 0.0f;

// Convert render debug input ID into GLFW equivalent
int getInputId(uint32_t id)
{
	int ret = -1;

	switch (id)
	{
		case RENDER_DEBUG::InputIds::WKEY_A:
			ret = GLFW_KEY_A;
			break;
		case RENDER_DEBUG::InputIds::WKEY_B:
			ret = GLFW_KEY_B;
			break;
		case RENDER_DEBUG::InputIds::WKEY_C:
			ret = GLFW_KEY_C;
			break;
		case RENDER_DEBUG::InputIds::WKEY_D:
			ret = GLFW_KEY_D;
			break;
		case RENDER_DEBUG::InputIds::WKEY_E:
			ret = GLFW_KEY_E;
			break;
		case RENDER_DEBUG::InputIds::WKEY_F:
			ret = GLFW_KEY_F;
			break;
		case RENDER_DEBUG::InputIds::WKEY_G:
			ret = GLFW_KEY_G;
			break;
		case RENDER_DEBUG::InputIds::WKEY_H:
			ret = GLFW_KEY_H;
			break;
		case RENDER_DEBUG::InputIds::WKEY_I:
			ret = GLFW_KEY_I;
			break;
		case RENDER_DEBUG::InputIds::WKEY_J:
			ret = GLFW_KEY_J;
			break;
		case RENDER_DEBUG::InputIds::WKEY_K:
			ret = GLFW_KEY_K;
			break;
		case RENDER_DEBUG::InputIds::WKEY_L:
			ret = GLFW_KEY_L;
			break;
		case RENDER_DEBUG::InputIds::WKEY_M:
			ret = GLFW_KEY_M;
			break;
		case RENDER_DEBUG::InputIds::WKEY_N:
			ret = GLFW_KEY_N;
			break;
		case RENDER_DEBUG::InputIds::WKEY_O:
			ret = GLFW_KEY_O;
			break;
		case RENDER_DEBUG::InputIds::WKEY_P:
			ret = GLFW_KEY_P;
			break;
		case RENDER_DEBUG::InputIds::WKEY_Q:
			ret = GLFW_KEY_Q;
			break;
		case RENDER_DEBUG::InputIds::WKEY_R:
			ret = GLFW_KEY_R;
			break;
		case RENDER_DEBUG::InputIds::WKEY_S:
			ret = GLFW_KEY_S;
			break;
		case RENDER_DEBUG::InputIds::WKEY_T:
			ret = GLFW_KEY_T;
			break;
		case RENDER_DEBUG::InputIds::WKEY_U:
			ret = GLFW_KEY_U;
			break;
		case RENDER_DEBUG::InputIds::WKEY_V:
			ret = GLFW_KEY_V;
			break;
		case RENDER_DEBUG::InputIds::WKEY_W:
			ret = GLFW_KEY_W;
			break;
		case RENDER_DEBUG::InputIds::WKEY_X:
			ret = GLFW_KEY_X;
			break;
		case RENDER_DEBUG::InputIds::WKEY_Y:
			ret = GLFW_KEY_Y;
			break;
		case RENDER_DEBUG::InputIds::WKEY_Z:
			ret = GLFW_KEY_Z;
			break;
		case RENDER_DEBUG::InputIds::WKEY_0:
			ret = GLFW_KEY_0;
			break;
		case RENDER_DEBUG::InputIds::WKEY_1:
			ret = GLFW_KEY_1;
			break;
		case RENDER_DEBUG::InputIds::WKEY_2:
			ret = GLFW_KEY_2;
			break;
		case RENDER_DEBUG::InputIds::WKEY_3:
			ret = GLFW_KEY_3;
			break;
		case RENDER_DEBUG::InputIds::WKEY_4:
			ret = GLFW_KEY_4;
			break;
		case RENDER_DEBUG::InputIds::WKEY_5:
			ret = GLFW_KEY_5;
			break;
		case RENDER_DEBUG::InputIds::WKEY_6:
			ret = GLFW_KEY_6;
			break;
		case RENDER_DEBUG::InputIds::WKEY_7:
			ret = GLFW_KEY_7;
			break;
		case RENDER_DEBUG::InputIds::WKEY_8:
			ret = GLFW_KEY_8;
			break;
		case RENDER_DEBUG::InputIds::WKEY_9:
			ret = GLFW_KEY_9;
			break;
		case RENDER_DEBUG::InputIds::WKEY_SPACE:
			ret = GLFW_KEY_SPACE;
			break;
		case RENDER_DEBUG::InputIds::WKEY_RETURN:
			ret = GLFW_KEY_ENTER;
			break;
		case RENDER_DEBUG::InputIds::WKEY_SHIFT:
//			ret = GLFW_KEY_SPACE;
			break;
		case RENDER_DEBUG::InputIds::WKEY_CONTROL:
//			ret = GLFW_KEY_SPACE;
			break;
		case RENDER_DEBUG::InputIds::WKEY_ESCAPE:
			ret = GLFW_KEY_ESCAPE;
			break;
		case RENDER_DEBUG::InputIds::WKEY_COMMA:
			ret = GLFW_KEY_COMMA;
			break;
		case RENDER_DEBUG::InputIds::WKEY_NUMPAD0:
			ret = GLFW_KEY_KP_0;
			break;
		case RENDER_DEBUG::InputIds::WKEY_NUMPAD1:
			ret = GLFW_KEY_KP_1;
			break;
		case RENDER_DEBUG::InputIds::WKEY_NUMPAD2:
			ret = GLFW_KEY_KP_2;
			break;
		case RENDER_DEBUG::InputIds::WKEY_NUMPAD3:
			ret = GLFW_KEY_KP_3;
			break;
		case RENDER_DEBUG::InputIds::WKEY_NUMPAD4:
			ret = GLFW_KEY_KP_4;
			break;
		case RENDER_DEBUG::InputIds::WKEY_NUMPAD5:
			ret = GLFW_KEY_KP_5;
			break;
		case RENDER_DEBUG::InputIds::WKEY_NUMPAD6:
			ret = GLFW_KEY_KP_6;
			break;
		case RENDER_DEBUG::InputIds::WKEY_NUMPAD7:
			ret = GLFW_KEY_KP_7;
			break;
		case RENDER_DEBUG::InputIds::WKEY_NUMPAD8:
			ret = GLFW_KEY_KP_8;
			break;
		case RENDER_DEBUG::InputIds::WKEY_NUMPAD9:
			ret = GLFW_KEY_KP_9;
			break;
		case RENDER_DEBUG::InputIds::WKEY_MULTIPLY:
			ret = GLFW_KEY_KP_MULTIPLY;
			break;
		case RENDER_DEBUG::InputIds::WKEY_ADD:
			ret = GLFW_KEY_KP_ADD;
			break;
		case RENDER_DEBUG::InputIds::WKEY_SEPARATOR:
//			ret = GLFW_KEY_SPACE;
			break;
		case RENDER_DEBUG::InputIds::WKEY_SUBTRACT:
			ret = GLFW_KEY_KP_SUBTRACT;
			break;
		case RENDER_DEBUG::InputIds::WKEY_DECIMAL:
			ret = GLFW_KEY_KP_DECIMAL;
			break;
		case RENDER_DEBUG::InputIds::WKEY_DIVIDE:
			ret = GLFW_KEY_KP_DIVIDE;
			break;
		case RENDER_DEBUG::InputIds::WKEY_F1:
			ret = GLFW_KEY_F1;
			break;
		case RENDER_DEBUG::InputIds::WKEY_F2:
			ret = GLFW_KEY_F2;
			break;
		case RENDER_DEBUG::InputIds::WKEY_F3:
			ret = GLFW_KEY_F3;
			break;
		case RENDER_DEBUG::InputIds::WKEY_F4:
			ret = GLFW_KEY_F4;
			break;
		case RENDER_DEBUG::InputIds::WKEY_F5:
			ret = GLFW_KEY_F5;
			break;
		case RENDER_DEBUG::InputIds::WKEY_F6:
			ret = GLFW_KEY_F6;
			break;
		case RENDER_DEBUG::InputIds::WKEY_F7:
			ret = GLFW_KEY_F7;
			break;
		case RENDER_DEBUG::InputIds::WKEY_F8:
			ret = GLFW_KEY_F8;
			break;
		case RENDER_DEBUG::InputIds::WKEY_F9:
			ret = GLFW_KEY_F9;
			break;
		case RENDER_DEBUG::InputIds::WKEY_F10:
			ret = GLFW_KEY_F10;
			break;
		case RENDER_DEBUG::InputIds::WKEY_F11:
			ret = GLFW_KEY_F11;
			break;
		case RENDER_DEBUG::InputIds::WKEY_F12:
			ret = GLFW_KEY_F12;
			break;
		case RENDER_DEBUG::InputIds::WKEY_TAB:
			ret = GLFW_KEY_TAB;
			break;
		case RENDER_DEBUG::InputIds::WKEY_BACKSPACE:
			ret = GLFW_KEY_BACKSPACE;
			break;
		case RENDER_DEBUG::InputIds::WKEY_PRIOR:
			ret = GLFW_KEY_PAGE_UP;
			break;
		case RENDER_DEBUG::InputIds::WKEY_NEXT:
			ret = GLFW_KEY_PAGE_DOWN;
			break;
		case RENDER_DEBUG::InputIds::WKEY_UP:
			ret = GLFW_KEY_UP;
			break;
		case RENDER_DEBUG::InputIds::WKEY_DOWN:
			ret = GLFW_KEY_DOWN;
			break;
		case RENDER_DEBUG::InputIds::WKEY_LEFT:
			ret = GLFW_KEY_LEFT;
			break;
		case RENDER_DEBUG::InputIds::WKEY_RIGHT:
			ret = GLFW_KEY_RIGHT;
			break;
		case RENDER_DEBUG::InputIds::WKEY_HOME:
			ret = GLFW_KEY_HOME;
			break;
		case RENDER_DEBUG::InputIds::SCAN_CODE_LEFT:
			ret = GLFW_KEY_A;
			break;
		case RENDER_DEBUG::InputIds::SCAN_CODE_RIGHT:
			ret = GLFW_KEY_D;
			break;
		case RENDER_DEBUG::InputIds::SCAN_CODE_FORWARD:
			ret = GLFW_KEY_W;
			break;
		case RENDER_DEBUG::InputIds::SCAN_CODE_BACKWARD:
			ret = GLFW_KEY_S;
			break;
	}

	return ret;
}

class MouseMove
{
public:
	bool	mLeftMouseButton;
	bool	mRightMouseButton;
	int32_t	mMouseX;
	int32_t mMouseY;
	float	mDX;
	float	mDY;
};

typedef std::vector< MouseMove > MouseMoveVector;

class InputCaptureImpl : public InputCapture
{
public:

	void addMouseMove(int32_t mouseX, int32_t mouseY, float dx, float dy)
	{
		mMouseX = mouseX;
		mMouseY = mouseY;
		MouseMove mm;
		mm.mMouseX = mouseX;
		mm.mMouseY = mouseY;
		mm.mDX = dx;
		mm.mDY = dy;
		mm.mLeftMouseButton = mLeftMouse;
		mm.mRightMouseButton = mRightMouse;
		mMouseMovements.push_back(mm);
	}

	bool isRightMouse(void) const
	{
		return mRightMouse;
	}

	bool isLeftMouse(void) const
	{
		return mLeftMouse;
	}

	virtual bool mouseButton(int button, int action, int mods) override final
	{
		bool ret = false;

		if (button == 1)
		{
			if (action == GLFW_PRESS)
			{
				mRightMouse = true;
			}
			else if (action == GLFW_RELEASE)
			{
				mRightMouse = false;
			}
		}
		else if (button == 0)
		{
			if (action == GLFW_PRESS)
			{
				mLeftMouse = true;
			}
			else if (action == GLFW_RELEASE)
			{
				mLeftMouse = false;
			}
		}

		return ret;
	}

	bool			mLeftMouse{ false };
	bool			mRightMouse{ false };
	int32_t			mMouseX{ 0 };
	int32_t			mMouseY{ 0 };
	MouseMoveVector	mMouseMovements;
};

static InputCaptureImpl gInputCapture;



class DebugViewInput : public debugview::InputState
{
public:
	DebugViewInput(GLFWwindow *window,simplecamera::SimpleCamera *simpleCamera) : mWindow(window), mSimpleCamera(simpleCamera)
	{

	}

	virtual uint32_t getMouseMovementCount(void) override final
	{
		return uint32_t(gInputCapture.mMouseMovements.size());
	}

	virtual bool getMouseMovement(uint32_t index, RENDER_DEBUG::InputEvent &ie) override final
	{
		bool ret = false;

		if (index < gInputCapture.mMouseMovements.size())
		{
			MouseMove &mm = gInputCapture.mMouseMovements[index];
			getInputEventProperties(ie);
			ie.mMouseX  = mm.mMouseX;
			ie.mMouseY  = mm.mMouseY;
			ie.mMouseDX = mm.mDX;
			ie.mMouseDY = mm.mDY;
			ret = true;
		}

		return ret;
	}

	virtual void clearMouseMovement(void) override final
	{
		gInputCapture.mMouseMovements.clear();
	}

	virtual bool getKeyState(uint32_t id) override final
	{
		bool ret = false;

		if (!ImGui::IsAnyItemFocused())
		{
			if (id == RENDER_DEBUG::InputIds::MOUSE_BUTTON_LEFT)
			{
				ret = gInputCapture.mLeftMouse;
			}
			else if (id == RENDER_DEBUG::InputIds::MOUSE_BUTTON_RIGHT)
			{
				ret = gInputCapture.mRightMouse;
			}
			else if (id == RENDER_DEBUG::InputIds::MOUSE_MOVE)
			{
				ret = true;
			}
			else
			{
				int wkey = getInputId(id);
				if (wkey >= 0)
				{
					ret = glfwGetKey(mWindow, wkey) == GLFW_PRESS;
				}
			}
		}
		return ret;
	}


	virtual void getInputEventProperties(RENDER_DEBUG::InputEvent &ie) override final
	{
		if (mSimpleCamera)
		{
			nvmath::Vec3 position(mSimpleCamera->getPosition());
			nvmath::Vec3 dir(mSimpleCamera->getDirection());

			ie.mEyePosition[0] = position.x;
			ie.mEyePosition[1] = position.y;
			ie.mEyePosition[2] = position.z;

			ie.mEyeDirection[0] = dir.x;
			ie.mEyeDirection[1] = dir.y;
			ie.mEyeDirection[2] = dir.z;

			ie.mMouseX = gInputCapture.mMouseX;
			ie.mMouseY = gInputCapture.mMouseY;

			ie.mMouseDX = 0;
			ie.mMouseDY = 0;
	
			ie.mWindowSizeX = SCR_WIDTH;
			ie.mWindowSizeY = SCR_HEIGHT;
		}
	}

	GLFWwindow					*mWindow{ nullptr };
	simplecamera::SimpleCamera	*mSimpleCamera{ nullptr };
};




char *lastSlash(char *str)
{
	char *ret = nullptr;

	while (*str)
	{
		if (*str == '/' || *str == '\\')
		{
			ret = str;
		}
		str++;
	}

	return ret;
}

static nvmath::Mat44 getMat44(const glm::mat4 &m)
{
	nvmath::Mat44 ret;

	float *dest = &ret.column0.x;
#if 1
	memcpy(dest, &m, sizeof(ret));
#else
	dest[0 * 4 + 0] =  	m[0][0];
	dest[0 * 4 + 1] =  	m[1][0];
	dest[0 * 4 + 2] =  	m[2][0];
	dest[0 * 4 + 3] =  	m[3][0];

	dest[1 * 4 + 0] =  	m[0][1];
	dest[1 * 4 + 1] =  	m[1][1];
	dest[1 * 4 + 2] =  	m[2][1];
	dest[1 * 4 + 3] =  	m[3][1];

	dest[2 * 4 + 0] =  	m[0][2];
	dest[2 * 4 + 1] =  	m[1][2];
	dest[2 * 4 + 2] =  	m[2][2];
	dest[2 * 4 + 3] =  	m[3][2];

	dest[3 * 4 + 0] =  	m[3][0];
	dest[3 * 4 + 1] =  	m[3][1];
	dest[3 * 4 + 2] =  	m[3][2];
	dest[3 * 4 + 3] =  	m[3][3];
#endif
	return ret;
}

static glm::mat4 getMat4(const float *m)
{
	glm::mat4 ret;

#if 1
	memcpy(&ret, m, sizeof(ret));
#else
	ret[0][0] = m[0 * 4 + 0];
	ret[1][0] = m[0 * 4 + 1];
	ret[2][0] = m[0 * 4 + 2];
	ret[3][0] = m[0 * 4 + 3];

	ret[0][1] = m[1 * 4 + 0];
	ret[1][1] = m[1 * 4 + 1];
	ret[2][1] = m[1 * 4 + 2];
	ret[3][1] = m[1 * 4 + 3];

	ret[0][2] = m[2 * 4 + 0];
	ret[1][2] = m[2 * 4 + 1];
	ret[2][2] = m[2 * 4 + 2];
	ret[3][2] = m[2 * 4 + 3];

	ret[3][0] = m[3 * 4 + 0];
	ret[3][1] = m[3 * 4 + 1];
	ret[3][2] = m[3 * 4 + 2];
	ret[3][3] = m[3 * 4 + 3];
#endif

	return ret;
}

static glm::vec3 getVec3(const float *v)
{
	glm::vec3 ret(v[0], v[1], v[2]);
	return ret;
}

#if 0
static glm::vec4 getVec4(const float *v)
{
	glm::vec4 ret(v[0], v[1], v[2],0);
	return ret;
}
#endif


int main()
{
	platform::disableSIGPIPE();
	// locate the media directory and set working directory to its parent
	char scratch[512];
	{
		char dataDir[512];
		platform::getExePath(scratch, 512);
		char *slash = lastSlash(scratch);
		bool found = false;
		while (slash)
		{
			*slash = 0;
			STRING_HELPER::stringFormat(dataDir, 512, "%s\\media", scratch);
			STRING_HELPER::normalizePatformPathSlashes(dataDir);
			bool isFile;
			if (platform::doesDirectoryExist(dataDir, isFile))
			{
				found = true;
				break;
			}
			slash = STRING_HELPER::lastSlash(scratch);
		}
		if (found) // we found the data directory!
		{
			platform::changeDir(scratch);
			std::cout << "Running in directory '" << scratch << "'" << std::endl;
		}
		else
		{
			std::cout << "Warning: failed to find media directory" << std::endl;
			exit(1);
		}
	}

    // glfw: initialize and configure
    // ------------------------------
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE); // uncomment this statement to fix compilation on OS X
#endif

	gDebugView = debugview::DebugView::create(scratch);
	if (gDebugView)
	{
		if (gDebugView->isValid())
		{
			gCamera = gDebugView->getSimpleCamera();
			gRenderOptions = gDebugView->getRenderOptions();
		}
		else
		{
			gDebugView->release();
			gDebugView = nullptr;
		}
	}

	if (!gDebugView)
	{
		tinyfd_messageBox("Failed to initialize RenderDebug : Exiting application.",
			"Is DebugView2 already running?",
			"ok",
			"error", 0);
		exit(1);
	}


	if (gRenderOptions)
	{
		gRenderOptions->getWindowSize(SCR_WIDTH, SCR_HEIGHT);
	}


    // glfw window creation
    // --------------------
    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "DebugView 2.0 : NVIDIA Corporation", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
	if (gRenderOptions)
	{
		int32_t posX, posY;
		gRenderOptions->getWindowPos(posX, posY);
		glfwSetWindowPos(window, posX, posY);
	}

	DebugViewInput dvi(window, gCamera);
	if (gDebugView)
	{
		gDebugView->setInputState(&dvi);
	}


    glfwMakeContextCurrent(window);
	glfwSwapInterval(1); // Enable vsync
//    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);

	// Setup Dear ImGui binding
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO(); (void)io;
	//io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;  // Enable Keyboard Controls
	//io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;   // Enable Gamepad Controls
	ImGui_ImplGlfwGL3_Init(window, true);
	ImGui_ImplSetInputCapture(&gInputCapture);

	// Setup style
	ImGui::StyleColorsLight();

	// Load Fonts
	// - If no fonts are loaded, dear imgui will use the default font. You can also load multiple fonts and use ImGui::PushFont()/PopFont() to select them. 
	// - AddFontFromFileTTF() will return the ImFont* so you can store it if you need to select the font among multiple. 
	// - If the file cannot be loaded, the function will return NULL. Please handle those errors in your application (e.g. use an assertion, or display an error and quit).
	// - The fonts will be rasterized at a given size (w/ oversampling) and stored into a texture when calling ImFontAtlas::Build()/GetTexDataAsXXXX(), which ImGui_ImplXXXX_NewFrame below will call.
	// - Read 'misc/fonts/README.txt' for more instructions and details.
	// - Remember that in C/C++ if you want to include a backslash \ in a string literal you need to write a double backslash \\ !
	//io.Fonts->AddFontDefault();
	io.Fonts->AddFontFromFileTTF("media/fonts/Roboto-Medium.ttf", 16.0f);
	io.Fonts->AddFontFromFileTTF("media/fonts/Cousine-Regular.ttf", 15.0f);
	io.Fonts->AddFontFromFileTTF("media/fonts/DroidSans.ttf", 16.0f);
	io.Fonts->AddFontFromFileTTF("media/fonts/ProggyTiny.ttf", 10.0f);


    // tell GLFW to capture our mouse
//    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
	glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);


    // glad: load all OpenGL function pointers
    // ---------------------------------------
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    // configure global opengl state
    // -----------------------------
    glEnable(GL_DEPTH_TEST);

    // build and compile shaders
    // -------------------------
    Shader shader("media/shadow_mapping.vs", "media/shadow_mapping.fs");
    Shader simpleDepthShader("media/shadow_mapping_depth.vs", "media/shadow_mapping_depth.fs");
    Shader debugDepthQuad("media/debug_quad.vs", "media/debug_quad_depth.fs");
#if ENABLE_LINES
	Shader lines("media/lines.vs", "media/lines.fs");
#endif

    // configure depth map FBO
    // -----------------------
    const unsigned int SHADOW_WIDTH = 4096, SHADOW_HEIGHT = 4096;
    unsigned int depthMapFBO;
    glGenFramebuffers(1, &depthMapFBO);
    // create depth texture
    unsigned int depthMap;
    glGenTextures(1, &depthMap);
    glBindTexture(GL_TEXTURE_2D, depthMap);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, SHADOW_WIDTH, SHADOW_HEIGHT, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    float borderColor[] = { 1.0, 1.0, 1.0, 1.0 };
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);
    // attach depth texture as FBO's depth buffer
    glBindFramebuffer(GL_FRAMEBUFFER, depthMapFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthMap, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);


    // shader configuration
    // --------------------
    shader.use();
    shader.setInt("diffuseTexture", 0);
    shader.setInt("shadowMap", 1);
    debugDepthQuad.use();
    debugDepthQuad.setInt("depthMap", 0);

    // lighting info
    // -------------
    glm::vec3 lightPos(-3.0f, 4.0f, -5.0f);


    // render loop
    // -----------
    while (!glfwWindowShouldClose(window))
    {

		bool showWindows = true; // !gInputCapture.isRightMouse();

		// You can read the io.WantCaptureMouse, io.WantCaptureKeyboard flags to tell if dear imgui wants to use your inputs.
		// - When io.WantCaptureMouse is true, do not dispatch mouse input data to your main application.
		// - When io.WantCaptureKeyboard is true, do not dispatch keyboard input data to your main application.
		// Generally you may always pass all inputs to dear imgui, and hide them from your application based on those two flags.
		glfwPollEvents();
		ImGui_ImplGlfwGL3_NewFrame();

		if (gDebugView)
		{
			gDebugView->process(showWindows);
			if (gDebugView->isQuit())
			{
				glfwSetWindowShouldClose(window, 1);
			}
		}

        // per-frame time logic
        // --------------------
        float currentFrame = glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // input
        // -----
        processInput(window);

        // change light position over time
#if 0
        lightPos.x = sin(glfwGetTime()) * 3.0f;
        lightPos.z = cos(glfwGetTime()) * 2.0f;
        lightPos.y = 5.0 + cos(glfwGetTime()) * 1.0f;
#endif

        // render
        // ------
        glClearColor(0.4f, 0.4f, 0.4f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // 1. render depth of scene to texture (from light's perspective)
        // --------------------------------------------------------------
        glm::mat4 lightProjection, lightView;
        glm::mat4 lightSpaceMatrix;

		float near_plane = 1.0f;
		float far_plane = 7.5f; 
		float lightProjectionDistance = 10.0f;
		if (gRenderOptions)
		{
			const float *lpos = gRenderOptions->getLightPosition();
			lightPos.x = lpos[0];
			lightPos.y = lpos[1];
			lightPos.z = lpos[2];
			near_plane = gRenderOptions->getNearPlane();
			far_plane = gRenderOptions->getFarPlane();
			lightProjectionDistance = gRenderOptions->getShadowProjectionDistance();
		}

        lightProjection = glm::ortho(-lightProjectionDistance, lightProjectionDistance, -lightProjectionDistance, lightProjectionDistance, near_plane, far_plane);
        lightView = glm::lookAt(lightPos, glm::vec3(0.0f), glm::vec3(0.0, 1.0, 0.0));
        lightSpaceMatrix = lightProjection * lightView;
        // render scene from light's point of view
        simpleDepthShader.use();
        simpleDepthShader.setMat4("lightSpaceMatrix", lightSpaceMatrix);

        glViewport(0, 0, SHADOW_WIDTH, SHADOW_HEIGHT);
        glBindFramebuffer(GL_FRAMEBUFFER, depthMapFBO);
        glClear(GL_DEPTH_BUFFER_BIT);

        renderScene(simpleDepthShader);

        glBindFramebuffer(GL_FRAMEBUFFER, 0);

		glfwGetFramebufferSize(window, &SCR_WIDTH, &SCR_HEIGHT);
		if (gRenderOptions)
		{
			gRenderOptions->setWindowSize(SCR_WIDTH, SCR_HEIGHT);
			int32_t posX, posY;
			gRenderOptions->getWindowPos(posX, posY);
			glfwGetWindowPos(window, &posX, &posY);
			gRenderOptions->setWindowPos(posX, posY);
		}
		glViewport(0, 0, SCR_WIDTH, SCR_HEIGHT);

		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		{
			// 2. render scene as normal using the generated depth/shadow map  
			// --------------------------------------------------------------
			glViewport(0, 0, SCR_WIDTH, SCR_HEIGHT);
			glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

			shader.use();

			glm::mat4 projection = glm::perspective(glm::radians(gCamera->getZoom()), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 100.0f);

			glm::mat4 view = getMat4(gCamera->getViewMatrix());
			view = glm::inverse(view);
			if (gDebugView)
			{
				nvmath::Mat44 _proj = getMat44(projection);
				nvmath::Mat44 _view;
				memcpy(&_view, gCamera->getViewMatrix(), sizeof(view));
				gDebugView->setViewProj(_view, _proj,SCR_WIDTH, SCR_HEIGHT);
			}

			shader.setMat4("projection", projection);
			shader.setMat4("view", view);

			// set light uniforms
			shader.setVec3("viewPos", getVec3(gCamera->getPosition()));
			shader.setVec3("lightPos", lightPos);
			shader.setMat4("lightSpaceMatrix", lightSpaceMatrix);

			glActiveTexture(GL_TEXTURE1);
			glBindTexture(GL_TEXTURE_2D, depthMap);
			renderScene(shader);

#if ENABLE_LINES
			lines.use();
			lines.setMat4("projection", projection);
			lines.setMat4("view", view);
			renderLines(lines);
#endif
		}

#if 0
        // render Depth map to quad for visual debugging
        // ---------------------------------------------
        debugDepthQuad.use();
        debugDepthQuad.setFloat("near_plane", near_plane);
        debugDepthQuad.setFloat("far_plane", far_plane);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, depthMap);
        renderQuad();
#endif

		ImGui::Render();
		ImGui_ImplGlfwGL3_RenderDrawData(ImGui::GetDrawData());

        // glfw: swap buffers and poll IO events (keys pressed/released, mouse moved etc.)
        // -------------------------------------------------------------------------------
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

	if (gDebugView)
	{
		gDebugView->release();
		gDebugView = nullptr;
	}

	// Cleanup
	ImGui_ImplGlfwGL3_Shutdown();
	ImGui::DestroyContext();


    glfwTerminate();
    return 0;
}

class SetShaderPropertiesImpl : public debugview::SetShaderProperties
{
public:
	SetShaderPropertiesImpl(const Shader &shader) : mShader(&shader)
	{

	}

	virtual void setCullMode(CullMode mode) override final
	{
		switch (mode)
		{
		case debugview::SetShaderProperties::FRONT:
			glEnable(GL_CULL_FACE);
			glCullFace(GL_FRONT);
			glFrontFace(GL_CW);
			break;
		case debugview::SetShaderProperties::BACK:
			glEnable(GL_CULL_FACE);
			glCullFace(GL_BACK);
			glFrontFace(GL_CW);
			break;
		case debugview::SetShaderProperties::NONE:
			glDisable(GL_CULL_FACE);
			break;
		}
	}

	virtual void setTexture(uint32_t textureId) override final
	{
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, textureId);
	}

	virtual void setModelMatrix(const float instancePose[12]) override final
	{
		glm::mat4 model;

		model[0][0] = instancePose[3];
		model[0][1] = instancePose[4];
		model[0][2] = instancePose[5];

		model[1][0] = instancePose[6];
		model[1][1] = instancePose[7];
		model[1][2] = instancePose[8];

		model[2][0] = instancePose[9];
		model[2][1] = instancePose[10];
		model[2][2] = instancePose[11];

		model[3][0] = instancePose[0];
		model[3][1] = instancePose[1];
		model[3][2] = instancePose[2];

		mShader->setMat4("model", model);
	}

	const Shader *mShader{ nullptr };
};

#if ENABLE_LINES
void renderLines(const Shader &shader)
{
	if (gDebugView)
	{
		SetShaderPropertiesImpl smm(shader);
		gDebugView->renderLines(&smm);
	}
}
#endif

// renders the 3D scene
// --------------------
void renderScene(const Shader &shader)
{
	if (gDebugView)
	{
		SetShaderPropertiesImpl smm(shader);
		gDebugView->render3D(&smm);
	}
}


// renderQuad() renders a 1x1 XY quad in NDC
// -----------------------------------------
unsigned int quadVAO = 0;
unsigned int quadVBO;
void renderQuad()
{
    if (quadVAO == 0)
    {
        float quadVertices[] = {
            // positions        // texture Coords
            -1.0f,  1.0f, 0.0f, 0.0f, 1.0f,
            -1.0f, -1.0f, 0.0f, 0.0f, 0.0f,
             1.0f,  1.0f, 0.0f, 1.0f, 1.0f,
             1.0f, -1.0f, 0.0f, 1.0f, 0.0f,
        };
        // setup plane VAO
        glGenVertexArrays(1, &quadVAO);
        glGenBuffers(1, &quadVBO);
        glBindVertexArray(quadVAO);
        glBindBuffer(GL_ARRAY_BUFFER, quadVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), &quadVertices, GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    }
    glBindVertexArray(quadVAO);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glBindVertexArray(0);
}

// process all input: query GLFW whether relevant keys are pressed/released this frame and react accordingly
// ---------------------------------------------------------------------------------------------------------
void processInput(GLFWwindow *window)
{
	if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
		glfwSetWindowShouldClose(window, true);

	if (gDebugView && gDebugView->useRemoteCamera())
	{
		return;
	}
	if (ImGui::IsMouseHoveringAnyWindow())
	{
		return;
	}

	if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
	{
		gCamera->processKeyboard(simplecamera::SimpleCamera_Movement::FORWARD, deltaTime);
	}
	if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
	{
		gCamera->processKeyboard(simplecamera::SimpleCamera_Movement::BACKWARD, deltaTime);
	}
	if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
	{
		gCamera->processKeyboard(simplecamera::SimpleCamera_Movement::LEFT, deltaTime);
	}
	if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
	{
		gCamera->processKeyboard(simplecamera::SimpleCamera_Movement::RIGHT, deltaTime);
	}
	if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
	{
		gCamera->processKeyboard(simplecamera::SimpleCamera_Movement::UP, deltaTime);
	}
	if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS)
	{
		gCamera->processKeyboard(simplecamera::SimpleCamera_Movement::DOWN, deltaTime);
	}
	if (glfwGetKey(window, GLFW_KEY_HOME) == GLFW_PRESS)
	{
		gCamera->processKeyboard(simplecamera::SimpleCamera_Movement::HOME, deltaTime);
	}
	if (glfwGetKey(window, GLFW_KEY_KP_7) == GLFW_PRESS)
	{
		gCamera->processKeyboard(simplecamera::SimpleCamera_Movement::HOME, deltaTime);
	}
	if (glfwGetKey(window, GLFW_KEY_KP_8) == GLFW_PRESS)
	{
		gCamera->processKeyboard(simplecamera::SimpleCamera_Movement::FORWARD, deltaTime);
	}
	if (glfwGetKey(window, GLFW_KEY_KP_2) == GLFW_PRESS)
	{
		gCamera->processKeyboard(simplecamera::SimpleCamera_Movement::BACKWARD, deltaTime);
	}
	if (glfwGetKey(window, GLFW_KEY_KP_4) == GLFW_PRESS)
	{
		gCamera->processKeyboard(simplecamera::SimpleCamera_Movement::LEFT, deltaTime);
	}
	if (glfwGetKey(window, GLFW_KEY_KP_6) == GLFW_PRESS)
	{
		gCamera->processKeyboard(simplecamera::SimpleCamera_Movement::RIGHT, deltaTime);
	}
	if (glfwGetKey(window, GLFW_KEY_KP_9) == GLFW_PRESS)
	{
		gCamera->processKeyboard(simplecamera::SimpleCamera_Movement::UP, deltaTime);
	}
	if (glfwGetKey(window, GLFW_KEY_KP_3) == GLFW_PRESS)
	{
		gCamera->processKeyboard(simplecamera::SimpleCamera_Movement::DOWN, deltaTime);
	}
	if (glfwGetKey(window, GLFW_KEY_KP_ADD) == GLFW_PRESS)
	{
		gCamera->processKeyboard(simplecamera::SimpleCamera_Movement::FASTER, deltaTime);
	}
	if (glfwGetKey(window, GLFW_KEY_KP_SUBTRACT) == GLFW_PRESS)
	{
		gCamera->processKeyboard(simplecamera::SimpleCamera_Movement::SLOWER, deltaTime);
	}
	if (glfwGetKey(window, GLFW_KEY_0) == GLFW_PRESS)
	{
		gCamera->processKeyboard(simplecamera::SimpleCamera_Movement::NUM0, deltaTime);
	}
	if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS)
	{
		gCamera->processKeyboard(simplecamera::SimpleCamera_Movement::NUM1, deltaTime);
	}
	if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS)
	{
		gCamera->processKeyboard(simplecamera::SimpleCamera_Movement::NUM2, deltaTime);
	}
	if (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS)
	{
		gCamera->processKeyboard(simplecamera::SimpleCamera_Movement::NUM3, deltaTime);
	}
	if (glfwGetKey(window, GLFW_KEY_4) == GLFW_PRESS)
	{
		gCamera->processKeyboard(simplecamera::SimpleCamera_Movement::NUM4, deltaTime);
	}
	if (glfwGetKey(window, GLFW_KEY_5) == GLFW_PRESS)
	{
		gCamera->processKeyboard(simplecamera::SimpleCamera_Movement::NUM5, deltaTime);
	}
	if (glfwGetKey(window, GLFW_KEY_6) == GLFW_PRESS)
	{
		gCamera->processKeyboard(simplecamera::SimpleCamera_Movement::NUM6, deltaTime);
	}
	if (glfwGetKey(window, GLFW_KEY_7) == GLFW_PRESS)
	{
		gCamera->processKeyboard(simplecamera::SimpleCamera_Movement::NUM7, deltaTime);
	}
	if (glfwGetKey(window, GLFW_KEY_8) == GLFW_PRESS)
	{
		gCamera->processKeyboard(simplecamera::SimpleCamera_Movement::NUM8, deltaTime);
	}
	if (glfwGetKey(window, GLFW_KEY_9) == GLFW_PRESS)
	{
		gCamera->processKeyboard(simplecamera::SimpleCamera_Movement::NUM9, deltaTime);
	}
}

// glfw: whenever the window size changed (by OS or user resize) this callback function executes
// ---------------------------------------------------------------------------------------------
void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    // make sure the viewport matches the new window dimensions; note that width and 
    // height will be significantly larger than specified on retina displays.
    glViewport(0, 0, width, height);
}


// glfw: whenever the mouse moves, this callback is called
// -------------------------------------------------------
void mouse_callback(GLFWwindow* window, double xpos, double ypos)
{
	if (!gInputCapture.isRightMouse() && !gInputCapture.isLeftMouse() )
	{
		if (gDebugView)
		{
			gDebugView->mouseUp();
		}
		firstMouse = true;
		return;
	}

	if (ImGui::IsMouseHoveringAnyWindow() || gDebugView->inMenus() )
	{
		firstMouse = true;
		if (gDebugView)
		{
			gDebugView->mouseUp();
		}
		return;
	}

    if (firstMouse)
    {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos; // reversed since y-coordinates go from bottom to top

    lastX = xpos;
    lastY = ypos;

	if (gInputCapture.isRightMouse() && gDebugView )
	{
		gDebugView->mouseDown(xpos, ypos);
	}
	else
	{
		if (gDebugView)
		{
			gDebugView->mouseUp();
		}
	}

	if (gDebugView && gDebugView->useRemoteCamera())
	{
		if (gInputCapture.isLeftMouse())
		{
			gInputCapture.addMouseMove(int32_t(xpos), int32_t(ypos), xoffset, yoffset);
		}
		return;
	}

    gCamera->processMouseMovement(xoffset, yoffset);
}

// glfw: whenever the mouse scroll wheel scrolls, this callback is called
// ----------------------------------------------------------------------
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset)
{
    gCamera->processMouseScroll(yoffset);
}

