#include "QuarkCore/QuarkCore.hpp"
#include "QuarkInternal.hpp"
#include "Renderer/QuarkIRenderer.hpp"

#include <algorithm>

static int ToQuarkGamepadButton(SDL_GamepadButton button)
{
    switch (button)
    {
    case SDL_GAMEPAD_BUTTON_DPAD_UP:
        return GAMEPAD_BUTTON_LEFT_FACE_UP;
    case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:
        return GAMEPAD_BUTTON_LEFT_FACE_RIGHT;
    case SDL_GAMEPAD_BUTTON_DPAD_DOWN:
        return GAMEPAD_BUTTON_LEFT_FACE_DOWN;
    case SDL_GAMEPAD_BUTTON_DPAD_LEFT:
        return GAMEPAD_BUTTON_LEFT_FACE_LEFT;
    case SDL_GAMEPAD_BUTTON_NORTH:
        return GAMEPAD_BUTTON_RIGHT_FACE_UP;
    case SDL_GAMEPAD_BUTTON_EAST:
        return GAMEPAD_BUTTON_RIGHT_FACE_RIGHT;
    case SDL_GAMEPAD_BUTTON_SOUTH:
        return GAMEPAD_BUTTON_RIGHT_FACE_DOWN;
    case SDL_GAMEPAD_BUTTON_WEST:
        return GAMEPAD_BUTTON_RIGHT_FACE_LEFT;
    case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER:
        return GAMEPAD_BUTTON_LEFT_TRIGGER_1;
    case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER:
        return GAMEPAD_BUTTON_RIGHT_TRIGGER_1;
    case SDL_GAMEPAD_BUTTON_BACK:
        return GAMEPAD_BUTTON_MIDDLE_LEFT;
    case SDL_GAMEPAD_BUTTON_GUIDE:
        return GAMEPAD_BUTTON_MIDDLE;
    case SDL_GAMEPAD_BUTTON_START:
        return GAMEPAD_BUTTON_MIDDLE_RIGHT;
    case SDL_GAMEPAD_BUTTON_LEFT_STICK:
        return GAMEPAD_BUTTON_LEFT_THUMB;
    case SDL_GAMEPAD_BUTTON_RIGHT_STICK:
        return GAMEPAD_BUTTON_RIGHT_THUMB;
    default:
        return GAMEPAD_BUTTON_UNKNOWN;
    }
}

extern qci::IRenderer* g_pRenderer;
extern int g_LastKeyPressed;
extern KeyboardKey g_ExitKey;
namespace
{
    NativeEventCallback s_pfnNativeEventCallback = nullptr;

    Vec2 FingerToWindow(const SDL_TouchFingerEvent& finger)
    {
        int width = 0;
        int height = 0;
        if (g_Win.m_pWindow != nullptr)
        {
            SDL_GetWindowSize(g_Win.m_pWindow, &width, &height);
        }
        return Vec2{ (finger.x * static_cast<float>(width) + g_MouseOffset.x) * g_MouseScale.x,
                     (finger.y * static_cast<float>(height) + g_MouseOffset.y) * g_MouseScale.y };
    }

    int NextTouchId()
    {
        int id = 0;
        while (std::any_of(g_Win.m_vTouches.begin(), g_Win.m_vTouches.end(),
                           [id](const STouchState& touch)
                           {
                               return touch.m_Point.m_Id == id;
                           }))
        {
            ++id;
        }
        return id;
    }

    STouchState* FindTouch(SDL_FingerID fingerId)
    {
        const auto found = std::find_if(g_Win.m_vTouches.begin(), g_Win.m_vTouches.end(),
                                        [fingerId](const STouchState& touch)
                                        {
                                            return touch.m_FingerId == fingerId;
                                        });
        return found == g_Win.m_vTouches.end() ? nullptr : &*found;
    }

    void BeginTouchFrame()
    {
        std::erase_if(g_Win.m_vTouches,
                      [](const STouchState& touch)
                      {
                          return touch.m_Point.m_Phase == TOUCH_PHASE_ENDED ||
                              touch.m_Point.m_Phase == TOUCH_PHASE_CANCELED;
                      });
        for (STouchState& touch : g_Win.m_vTouches)
        {
            touch.m_Point.m_Phase = touch.m_EndPending ? touch.m_EndPhase : TOUCH_PHASE_STATIONARY;
            touch.m_Point.m_Delta = Vec2{};
            touch.m_EndPending = false;
        }
    }

    void HandleTouchEvent(const SDL_Event& event)
    {
        const SDL_TouchFingerEvent& finger = event.tfinger;
        const Vec2 position = FingerToWindow(finger);
        STouchState* pTouch = FindTouch(finger.fingerID);
        if (event.type == SDL_EVENT_FINGER_DOWN)
        {
            if (pTouch == nullptr)
            {
                STouchState touch;
                touch.m_FingerId = finger.fingerID;
                touch.m_Point.m_Id = NextTouchId();
                touch.m_Point.m_StartPosition = position;
                g_Win.m_vTouches.push_back(touch);
                pTouch = &g_Win.m_vTouches.back();
            }
            pTouch->m_Point.m_Phase = TOUCH_PHASE_BEGAN;
        }
        if (pTouch == nullptr)
        {
            return;
        }

        STouchPoint& point = pTouch->m_Point;
        if (event.type != SDL_EVENT_FINGER_DOWN)
        {
            point.m_Delta.x += position.x - point.m_Position.x;
            point.m_Delta.y += position.y - point.m_Position.y;
        }
        point.m_Position = position;
        point.m_Pressure = finger.pressure;
        if (event.type == SDL_EVENT_FINGER_MOTION && point.m_Phase == TOUCH_PHASE_STATIONARY)
        {
            point.m_Phase = TOUCH_PHASE_MOVED;
        }
        else if (event.type == SDL_EVENT_FINGER_UP || event.type == SDL_EVENT_FINGER_CANCELED)
        {
            const ETouchPointPhase endPhase =
                event.type == SDL_EVENT_FINGER_UP ? TOUCH_PHASE_ENDED : TOUCH_PHASE_CANCELED;
            if (point.m_Phase == TOUCH_PHASE_BEGAN)
            {
                pTouch->m_EndPending = true;
                pTouch->m_EndPhase = endPhase;
            }
            else
            {
                point.m_Phase = endPhase;
            }
        }
    }
} // anonymous

void PumpInput()
{
    g_Win.m_aPreviousKeys = g_Win.m_aCurrentKeys;
    g_Win.m_aPreviousMouseButtons = g_Win.m_aMouseButtons;
    g_Win.m_PreviousMousePosition = g_Win.m_MousePosition;
    g_Win.m_MouseWheel = {0.0f, 0.0f};
    g_Win.m_WindowResized = false;
    g_LastKeyPressed = 0;
    g_Win.m_vPressedChars.clear();
    for (auto& aButtons : g_Win.m_aGamepadPressed)
    {
        aButtons.fill(false);
    }
    for (auto& aButtons : g_Win.m_aGamepadReleased)
    {
        aButtons.fill(false);
    }
    g_Win.m_LastGamepadButtonPressed = -1;
    BeginTouchFrame();

    SDL_Event event;
    while (SDL_PollEvent(&event))
    {
        if (s_pfnNativeEventCallback != nullptr)
        {
            s_pfnNativeEventCallback(&event);
        }

        if (event.type == SDL_EVENT_DROP_FILE || event.type == SDL_EVENT_DROP_TEXT)
        {
            if (event.drop.data != nullptr)
            {
                constexpr size_t DROP_PATH_BUFFER_SIZE = 4096;
                char aDropPath[DROP_PATH_BUFFER_SIZE]{};
                CopyText(aDropPath, DROP_PATH_BUFFER_SIZE, event.drop.data);
                g_Win.m_vDroppedFiles.emplace_back(aDropPath);
            }
        }

        if (event.type == SDL_EVENT_QUIT || event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED)
        {
            g_Win.m_ShouldClose = true;
        }
        if (event.type == SDL_EVENT_WINDOW_RESIZED ||
            event.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED)
        {
            g_Win.m_WindowResized = true;
        }
        if (event.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED && g_pRenderer != nullptr)
        {
            g_pRenderer->RefreshViewport();
        }
        if (event.type == SDL_EVENT_FINGER_DOWN || event.type == SDL_EVENT_FINGER_MOTION ||
            event.type == SDL_EVENT_FINGER_UP || event.type == SDL_EVENT_FINGER_CANCELED)
        {
            HandleTouchEvent(event);
        }
        if (event.type == SDL_EVENT_MOUSE_WHEEL)
        {
            g_Win.m_MouseWheel.x += event.wheel.x;
            g_Win.m_MouseWheel.y += event.wheel.y;
        }
        if (event.type == SDL_EVENT_KEY_DOWN)
        {
            g_LastKeyPressed = event.key.key;
            if (g_ExitKey != KEY_NULL && ToSDLScancode(g_ExitKey) == event.key.scancode)
            {
                g_Win.m_ShouldClose = true;
            }
        }
        if (event.type == SDL_EVENT_TEXT_INPUT && event.text.text != nullptr)
        {
            for (const char* pText = event.text.text; *pText != '\0';)
            {
                int byteCount = 1;
                g_Win.m_vPressedChars.push_back(GetCodepointNext(pText, &byteCount));
                pText += std::max(1, byteCount);
            }
        }

        if (event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN ||
            event.type == SDL_EVENT_GAMEPAD_BUTTON_UP)
        {
            int gamepadCount = 0;
            SDL_JoystickID* pGamepadIds = SDL_GetGamepads(&gamepadCount);
            int gamepadIndex = -1;
            if (pGamepadIds != nullptr)
            {
                for (int i = 0; i < gamepadCount; ++i)
                {
                    if (pGamepadIds[i] == event.gbutton.which)
                    {
                        gamepadIndex = i;
                        break;
                    }
                }
                SDL_free(pGamepadIds);
            }

            const int button = ToQuarkGamepadButton(
                static_cast<SDL_GamepadButton>(event.gbutton.button));
            if (gamepadIndex >= 0 &&
                gamepadIndex < static_cast<int>(g_Win.m_aGamepadPressed.size()) &&
                button > GAMEPAD_BUTTON_UNKNOWN && button < GAMEPAD_BUTTON_COUNT)
            {
                if (event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN)
                {
                    g_Win.m_aGamepadPressed[static_cast<std::size_t>(gamepadIndex)]
                                        [static_cast<std::size_t>(button)] = true;
                    g_Win.m_LastGamepadButtonPressed = button;
                }
                else
                {
                    g_Win.m_aGamepadReleased[static_cast<std::size_t>(gamepadIndex)]
                                         [static_cast<std::size_t>(button)] = true;
                }
            }
        }
    }

    UpdateInputState();
    g_Win.m_InputPolled = true;
}

void SetNativeEventCallback(NativeEventCallback pfnCallback)
{
    s_pfnNativeEventCallback = pfnCallback;
}
