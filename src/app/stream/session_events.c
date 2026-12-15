#include "session_events.h"
#include "session_priv.h"


#if TARGET_WEBOS

/**
 * The TV remote arrives as an ordinary mouse and keyboard, with nothing in the event to tell it apart, so this goes by
 * what a remote can send. EXIT (holding BACK) and HOME still work: without them there'd be no way out of a stream.
 * A real USB mouse isn't affected when "Use mouse hardware" is on, as that is read from the device directly.
 */
static bool is_tv_remote_event(const SDL_Event *event) {
    switch (event->type) {
        case SDL_MOUSEMOTION:
        case SDL_MOUSEBUTTONDOWN:
        case SDL_MOUSEBUTTONUP:
        case SDL_MOUSEWHEEL:
            return true;
        case SDL_KEYDOWN:
        case SDL_KEYUP:
            switch ((unsigned int) event->key.keysym.scancode) {
                case SDL_SCANCODE_UP:
                case SDL_SCANCODE_DOWN:
                case SDL_SCANCODE_LEFT:
                case SDL_SCANCODE_RIGHT:
                case SDL_SCANCODE_RETURN:
                case SDL_SCANCODE_KP_ENTER:
                case SDL_SCANCODE_SELECT:
                case SDL_SCANCODE_WEBOS_BACK:
                case SDL_SCANCODE_WEBOS_CH_UP:
                case SDL_SCANCODE_WEBOS_CH_DOWN:
                case SDL_SCANCODE_WEBOS_RED:
                case SDL_SCANCODE_WEBOS_GREEN:
                case SDL_SCANCODE_WEBOS_YELLOW:
                case SDL_SCANCODE_WEBOS_BLUE:
                    return true;
                default:
                    return false;
            }
        default:
            return false;
    }
}

#endif

bool session_handle_input_event(session_t *session, const SDL_Event *event) {
    if (!session_accepting_input(session)) {
        return false;
    }
    stream_input_t *input = &session->input;
#if TARGET_WEBOS
    if (input->ignore_remote && is_tv_remote_event(event)) {
        return true;
    }
#endif
    switch (event->type) {
        case SDL_KEYDOWN:
        case SDL_KEYUP: {
            stream_input_handle_key(input, &event->key);
            break;
        }
        case SDL_CONTROLLERAXISMOTION: {
            stream_input_handle_caxis(input, &event->caxis);
            break;
        }
        case SDL_CONTROLLERBUTTONDOWN:
        case SDL_CONTROLLERBUTTONUP: {
            stream_input_handle_cbutton(input, &event->cbutton);
            break;
        }
        case SDL_CONTROLLERSENSORUPDATE: {
            stream_input_handle_csensor(input, &event->csensor);
            break;
        }
        case SDL_CONTROLLERTOUCHPADDOWN:
        case SDL_CONTROLLERTOUCHPADMOTION:
        case SDL_CONTROLLERTOUCHPADUP: {
            stream_input_handle_ctouchpad(input, &event->ctouchpad);
            break;
        }
        case SDL_CONTROLLERDEVICEADDED: {
            stream_input_handle_cdevice(input, &event->cdevice);
            break;
        }
        case SDL_MOUSEMOTION: {
            stream_input_handle_mmotion(input, &event->motion, false);
            break;
        }
        case SDL_MOUSEWHEEL: {
            if (!input->view_only && !input->no_sdl_mouse) {
                stream_input_handle_mwheel(input, &event->wheel);
            }
            break;
        }
        case SDL_MOUSEBUTTONDOWN:
        case SDL_MOUSEBUTTONUP: {
            if (!input->view_only && !input->no_sdl_mouse) {
                stream_input_handle_mbutton(input, &event->button);
            }
            break;
        }
        case SDL_TEXTINPUT: {
            stream_input_handle_text(input, &event->text);
            break;
        }
        case SDL_FINGERDOWN:
        case SDL_FINGERUP:
        case SDL_FINGERMOTION: {
            stream_input_handle_touch(input, &event->tfinger);
            break;
        }
        default:
            return false;
    }
    return true;
}

void session_update_touchpad_tap_hold(session_t *session) {
    if (!session_accepting_input(session)) {
        return;
    }

    stream_input_t *input = &session->input;
    if (input->touchpads != NULL) {
        stream_input_update_touchpad_tap_hold(input);
    }
}
