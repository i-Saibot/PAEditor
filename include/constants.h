#pragma once

namespace constants
{

inline constexpr QLatin1StringView EXAMPLE_FOR_INPUT("1609, 2, 1.0, 1.0, 1.0, 0.0, 0.0, 0.0, 1.0, 1.0, 1.0");
inline constexpr QLatin1StringView MODEL_SEARCH_LINK("<a href=\"https://idebase.romzes.com/sa\">%1</a>");

inline constexpr QLatin1StringView LATEST_RELEASE_URL("https://github.com/i-Saibot/PAEditor/releases");
inline constexpr QLatin1StringView RELEASE_API("https://api.github.com/repos/i-Saibot/PAEditor/releases/latest");

inline constexpr QLatin1StringView LANGUAGES_DIR("/data/languages/");

inline constexpr int DEFAULT_SKIN = 60;
inline constexpr int DIALOG_LIST_CLOSED = -1;
inline constexpr int INVALID_ANIMATION_ID = -1;

inline constexpr int MAX_BONE_COUNT = 18;
inline constexpr int AXIS_COUNT = 3;
inline constexpr int ATTACH_COLOR_COUNT = 2;

inline constexpr int MIN_ID_SKIN = 0;
inline constexpr int MAX_ID_SKIN = 65535;

inline constexpr int MAX_NOTE_LENGTH = 64;
inline constexpr int MAX_PROJECT_NAME_LENGTH = 64;

inline constexpr int MAX_ATTACH_SLOTS = 10;
inline constexpr int INVALID_MODEL_ID = -1;

inline constexpr int MIN_OBJECT_MODEL = 320;
inline constexpr int MAX_OBJECT_MODEL = 65535;

inline constexpr int MIN_CUSTOM_MODEL = -30000;
inline constexpr int MAX_CUSTOM_MODEL = -1000;

}