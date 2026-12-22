// PERIGEE stroke font: original vector glyphs (Hearthbound lineage),
// mixed case, no font files. Included inside client namespace.
#pragma once
// Text hierarchy (scale units; glyph cap height = 7*scale px):
// title 4.8 / heading 1.7 / subhead 1.42 / body 1.35 / small 1.15,
// with a hard floor of 1.02 in draw_text/text_width so nothing is
// ever rendered wiry-tiny again.
constexpr float kTextFloor = 1.02f;
constexpr float kAdvance = 6.05f;  // cycle231: tighter EVE-like spacing
// Proportional advance: narrow glyphs/space take less room, wide more.
inline float char_advance(char c) {
    switch (c) {
        case ' ': return 3.6f;
        case 'i': case 'l': case 'j': case 'I': case '1':
        case '.': case ',': case ':': case ';': case '!':
        case 39: case 124: return 4.3f;
        case 'm': case 'w': case 'M': case 'W': return 7.3f;
        default: return kAdvance;
    }
}

// Original vector stroke font (Pass 6 font fix): glyphs are polylines on
// a 5x7 grid, drawn as thick segments. Replaces the 5x7 bitmap whose
// fractional-scale gapped pixel quads broke strokes on the EliteBook.
// Mixed case, crisp at any scale, no font files/assets.
struct StrokeGlyph { const float* pts; int counts[4]; int lines; };
static const float g_65[] = {0,7,2.5,0,5,7,0.9,4.8,4.1,4.8};
static const float g_66[] = {0,0,0,7,0,0,3.1,0,4.5,1.1,4.5,2.4,3.1,3.5,0,3.5,3.1,3.5,4.7,4.6,4.7,5.9,3.1,7,0,7};
static const float g_67[] = {4.8,1.5,3.7,0.2,1.6,0.2,0.3,1.5,0.3,5.5,1.6,6.8,3.7,6.8,4.8,5.5};
static const float g_68[] = {0,0,0,7,0,0,2.8,0,4.7,1.8,4.7,5.2,2.8,7,0,7};
static const float g_69[] = {4.7,0,0,0,0,7,4.7,7,0,3.5,3.8,3.5};
static const float g_70[] = {4.7,0,0,0,0,7,0,3.5,3.8,3.5};
static const float g_71[] = {4.8,1.5,3.7,0.2,1.6,0.2,0.3,1.5,0.3,5.5,1.6,6.8,3.8,6.8,4.9,5.6,4.9,4.1,2.9,4.1};
static const float g_72[] = {0,0,0,7,5,0,5,7,0,3.5,5,3.5};
static const float g_73[] = {2.5,0,2.5,7,0.8,0,4.2,0,0.8,7,4.2,7};
static const float g_74[] = {4.7,0,4.7,5.4,3.6,6.8,1.6,6.8,0.4,5.6};
static const float g_75[] = {0,0,0,7,4.8,0,0.4,3.6,1.6,2.6,4.8,7};
static const float g_76[] = {0,0,0,7,4.7,7};
static const float g_77[] = {0,7,0,0,2.5,3.2,5,0,5,7};
static const float g_78[] = {0,7,0,0,5,7,5,0};
static const float g_79[] = {1.7,0.1,3.3,0.1,4.9,1.4,4.9,5.6,3.3,6.9,1.7,6.9,0.1,5.6,0.1,1.4,1.7,0.1};
static const float g_80[] = {0,7,0,0,3.2,0,4.7,1.3,4.7,2.7,3.2,4,0,4};
static const float g_81[] = {1.7,0.1,3.3,0.1,4.9,1.4,4.9,5.6,3.3,6.9,1.7,6.9,0.1,5.6,0.1,1.4,1.7,0.1,3.1,5.0,5.1,7.2};
static const float g_82[] = {0,7,0,0,3.2,0,4.7,1.3,4.7,2.7,3.2,4,0,4,2.4,4,3.4,5.4,4.9,7};
static const float g_83[] = {4.8,1.4,3.8,0.3,1.6,0.2,0.4,1.3,0.5,2.7,1.4,3.4,3.7,4.0,4.7,4.8,4.6,6.0,3.4,6.9,1.3,6.8,0.2,5.7};
static const float g_84[] = {0,0,5,0,2.5,0,2.5,7};
static const float g_85[] = {0,0,0,5.4,1.5,6.8,3.5,6.8,5,5.4,5,0};
static const float g_86[] = {0,0,2.5,7,5,0};
static const float g_87[] = {0,0,1.1,7,2.5,2.8,3.9,7,5,0};
static const float g_88[] = {0,0,5,7,5,0,0,7};
static const float g_89[] = {0,0,2.5,3.2,5,0,2.5,3.2,2.5,7};
static const float g_90[] = {0,0,5,0,0,7,5,7};
static const float g_97[] = {4.4,2.6,3.2,2.4,1.3,2.5,0.4,3.6,0.4,5.7,1.3,6.9,3.1,6.9,4.4,6.0,4.4,2.6,4.4,7};
static const float g_98[] = {0.6,0,0.6,7,0.6,3.4,1.8,2.5,3.6,2.5,4.6,3.7,4.6,5.8,3.6,6.9,1.8,6.9,0.6,6.1};
static const float g_99[] = {4.6,3.4,3.6,2.5,1.5,2.5,0.4,3.7,0.4,5.8,1.5,6.9,3.6,6.9,4.6,6.0};
static const float g_100[] = {4.4,0,4.4,7,4.4,3.4,3.2,2.5,1.4,2.5,0.4,3.7,0.4,5.8,1.4,6.9,3.2,6.9,4.4,6.1};
static const float g_101[] = {0.4,4.5,4.6,4.5,4.5,3.4,3.5,2.5,1.6,2.5,0.4,3.6,0.4,5.8,1.6,6.9,3.5,6.9,4.6,6.0};
static const float g_102[] = {4.5,0.7,3.4,0.1,1.9,0.4,1.6,1.9,1.6,7,0.3,2.9,3.5,2.9};
static const float g_103[] = {4.4,2.6,3.2,2.4,1.3,2.5,0.4,3.6,0.4,5.7,1.3,6.9,3.1,6.9,4.4,6.0,4.4,2.6,4.4,7.5,3.4,8.7,1.3,8.7,0.3,7.8};
static const float g_104[] = {0.6,0,0.6,7,0.6,3.6,1.8,2.6,3.6,2.6,4.5,3.8,4.5,7};
static const float g_105[] = {2.5,2.6,2.5,7,2.5,0.7,2.5,1.1};
static const float g_106[] = {3.8,2.6,3.8,7.6,2.8,8.7,1.0,8.6,3.8,0.7,3.8,1.1};
static const float g_107[] = {0.6,0,0.6,7,4.5,2.6,0.9,4.9,2.0,4.0,4.6,7};
static const float g_108[] = {2.0,0,2.0,6.3,2.7,7,3.9,7};
static const float g_109[] = {0.4,2.6,0.4,7,0.4,3.8,1.3,2.7,2.4,2.7,2.7,3.9,2.7,7,2.7,3.8,3.6,2.7,4.6,2.9,4.8,4.1,4.8,7};
static const float g_110[] = {0.6,2.6,0.6,7,0.6,3.7,1.8,2.6,3.6,2.6,4.5,3.8,4.5,7};
static const float g_111[] = {1.5,2.5,3.5,2.5,4.7,3.7,4.7,5.8,3.5,6.9,1.5,6.9,0.3,5.8,0.3,3.7,1.5,2.5};
static const float g_112[] = {0.6,2.6,0.6,8.8,0.6,3.5,1.8,2.5,3.6,2.5,4.6,3.7,4.6,5.8,3.6,6.9,1.8,6.9,0.6,6.1};
static const float g_113[] = {4.4,2.6,4.4,8.8,4.4,3.5,3.2,2.5,1.4,2.5,0.4,3.7,0.4,5.8,1.4,6.9,3.2,6.9,4.4,6.1};
static const float g_114[] = {0.7,2.6,0.7,7,0.7,3.9,1.8,2.7,3.4,2.6,4.4,3.1};
static const float g_115[] = {4.6,3.3,3.6,2.5,1.6,2.5,0.5,3.4,0.7,4.4,1.6,4.9,3.5,5.4,4.6,6.1,3.5,6.9,1.4,6.9,0.3,6.0};
static const float g_116[] = {2.4,0.7,2.4,6.1,3.2,6.9,4.2,6.9,0.5,2.8,4.3,2.8};
static const float g_117[] = {0.5,2.6,0.5,5.8,1.5,6.9,3.4,6.9,4.5,5.9,4.5,2.6,4.5,7};
static const float g_118[] = {0.2,2.6,2.5,7,4.8,2.6};
static const float g_119[] = {0,2.6,1.0,7,2.5,3.6,4.0,7,5,2.6};
static const float g_120[] = {0.4,2.6,4.6,7,4.6,2.6,0.4,7};
static const float g_121[] = {0.2,2.6,2.5,5.6,4.8,2.6,2.5,5.6,1.6,8.8};
static const float g_122[] = {0.4,2.6,4.6,2.6,0.4,7,4.6,7};
static const float g_48[] = {1.7,0.2,3.3,0.2,4.4,1.6,4.4,5.4,3.3,6.8,1.7,6.8,0.6,5.4,0.6,1.6,1.7,0.2,1.2,5.6,3.8,1.4};
static const float g_49[] = {1.0,1.6,2.7,0.2,2.7,7,0.9,7,4.5,7};
static const float g_50[] = {0.5,1.4,1.6,0.2,3.5,0.2,4.6,1.4,4.4,2.9,0.4,7,4.8,7};
static const float g_51[] = {0.5,1.2,1.8,0.2,3.5,0.2,4.6,1.4,3.8,3.2,1.8,3.5,3.8,3.2,4.7,4.6,4.5,6.0,3.3,6.9,1.5,6.9,0.4,5.9};
static const float g_52[] = {4.2,7,4.2,0,0.4,4.6,5,4.6,4.2,0,0.4,4.6};
static const float g_53[] = {4.7,0.2,0.7,0.2,0.6,3.0,3.3,2.8,4.7,4.1,4.5,6.0,3.2,6.9,1.3,6.9,0.3,5.8};
static const float g_54[] = {4.5,1.3,3.1,0.2,1.5,0.7,0.4,2.7,0.4,5.6,1.6,6.9,3.5,6.9,4.7,5.7,4.5,4.2,3.2,3.3,1.3,3.6,0.4,4.7};
static const float g_55[] = {0.3,0.2,4.9,0.2,2.6,7,1.5,3.6,3.9,3.6};
static const float g_56[] = {1.6,0.2,3.4,0.2,4.5,1.2,4.3,2.6,2.5,3.5,0.7,2.6,0.5,1.2,1.6,0.2,2.5,3.5,4.4,4.4,4.6,5.9,3.4,6.9,1.6,6.9,0.4,5.9,0.6,4.4,2.5,3.5};
static const float g_57[] = {0.5,5.7,2.0,6.8,3.7,6.1,4.6,4.1,4.6,1.4,3.4,0.1,1.5,0.1,0.3,1.3,0.5,2.9,1.8,3.8,3.8,3.4,4.6,2.3};
static const float g_32[] = {0,0};
static const float g_45[] = {0.6,3.5,4.4,3.5};
static const float g_46[] = {2.5,6.6,2.5,7.0};
static const float g_58[] = {2.5,1.6,2.5,2.0,2.5,5.2,2.5,5.6};
static const float g_47[] = {4.4,0,0.6,7};
static const float g_40[] = {3.8,0.2,2.0,1.4,1.4,3.5,2.0,5.6,3.8,6.8};
static const float g_41[] = {1.2,0.2,3.0,1.4,3.6,3.5,3.0,5.6,1.2,6.8};
static const float g_43[] = {2.5,1.2,2.5,5.8,0.4,3.5,4.6,3.5};
static const float g_37[] = {4.7,0,0.3,7,0.4,0.4,1.8,0.4,2.0,1.8,0.6,2.0,0.4,0.4,3.0,5.0,4.4,5.0,4.6,6.4,3.2,6.6,3.0,5.0};
static const float g_95[] = {0.2,7.4,4.8,7.4};
static const float g_33[] = {2.5,0.2,2.5,4.8,2.5,6.5,2.5,6.9};
static const float g_63[] = {0.6,1.4,1.7,0.2,3.5,0.2,4.6,1.4,4.2,2.9,2.5,4.0,2.5,5.2,2.5,6.6,2.5,7.0};
static const float g_44[] = {2.8,6.0,2.2,7.4};
static const float g_91[] = {4.0,0.2,1.6,0.2,1.6,6.8,4.0,6.8};
static const float g_93[] = {1.0,0.2,3.4,0.2,3.4,6.8,1.0,6.8};
static const float g_62[] = {0.8,0.8,4.2,3.5,0.8,6.2};
static const float g_60[] = {4.2,0.8,0.8,3.5,4.2,6.2};
static const float g_61[] = {0.5,2.6,4.5,2.6,0.5,4.6,4.5,4.6};
static const float g_36[] = {4.5,1.2,3.4,0.2,1.5,0.2,0.5,1.4,0.7,2.8,4.3,4.2,4.6,5.7,3.4,6.8,1.4,6.8,0.4,5.7,2.5,0,2.5,7.2};
static const float g_42[] = {2.5,1.0,2.5,6.0,0.7,2.2,4.3,4.8,4.3,2.2,0.7,4.8};
static const float g_35[] = {1.8,0.4,1.4,6.8,3.8,0.4,3.4,6.8,0.4,2.6,4.8,2.6,0.2,4.6,4.6,4.6};
static const float g_64[] = {4.4,5.8,3.2,6.8,1.4,6.6,0.3,5.0,0.5,2.2,2.0,0.4,3.8,0.8,4.6,2.6,4.2,5.2,3.0,5.8,2.0,5.2,2.0,3.2,3.2,2.8,3.8,3.8};
static const float g_38[] = {4.6,6.8,1.2,3.4,0.6,1.6,1.6,0.3,3.2,0.6,3.0,2.4,0.6,5.2,1.4,6.8,3.4,6.6,4.8,5.0};
static const float g_39[] = {2.8,0.2,2.2,1.8};
static const float g_34[] = {1.6,0.2,1.2,1.8,3.6,0.2,3.2,1.8};
static const float g_59[] = {2.5,1.6,2.5,2.0,2.8,5.4,2.2,7.2};
static const float g_126[] = {0.3,3.8,1.5,2.8,3.0,4.4,4.7,3.2};
static const float g_124[] = {2.5,0,2.5,7};
static const float g_92[] = {0.6,0,4.4,7};
const StrokeGlyph* stroke_glyph(char c) {
    static const std::map<char, StrokeGlyph> f = {
        {'A', {g_65, {3,2,0,0}, 2}},
        {'B', {g_66, {2,6,5,0}, 3}},
        {'C', {g_67, {8,0,0,0}, 1}},
        {'D', {g_68, {2,6,0,0}, 2}},
        {'E', {g_69, {4,2,0,0}, 2}},
        {'F', {g_70, {3,2,0,0}, 2}},
        {'G', {g_71, {10,0,0,0}, 1}},
        {'H', {g_72, {2,2,2,0}, 3}},
        {'I', {g_73, {2,2,2,0}, 3}},
        {'J', {g_74, {5,0,0,0}, 1}},
        {'K', {g_75, {2,2,2,0}, 3}},
        {'L', {g_76, {3,0,0,0}, 1}},
        {'M', {g_77, {5,0,0,0}, 1}},
        {'N', {g_78, {4,0,0,0}, 1}},
        {'O', {g_79, {9,0,0,0}, 1}},
        {'P', {g_80, {7,0,0,0}, 1}},
        {'Q', {g_81, {9,2,0,0}, 2}},
        {'R', {g_82, {7,2,0,0}, 2}},
        {'S', {g_83, {10,0,0,0}, 1}},
        {'T', {g_84, {2,2,0,0}, 2}},
        {'U', {g_85, {6,0,0,0}, 1}},
        {'V', {g_86, {3,0,0,0}, 1}},
        {'W', {g_87, {5,0,0,0}, 1}},
        {'X', {g_88, {2,2,0,0}, 2}},
        {'Y', {g_89, {3,2,0,0}, 2}},
        {'Z', {g_90, {4,0,0,0}, 1}},
        {'a', {g_97, {8,2,0,0}, 2}},
        {'b', {g_98, {2,8,0,0}, 2}},
        {'c', {g_99, {8,0,0,0}, 1}},
        {'d', {g_100, {2,8,0,0}, 2}},
        {'e', {g_101, {10,0,0,0}, 1}},
        {'f', {g_102, {5,2,0,0}, 2}},
        {'g', {g_103, {8,5,0,0}, 2}},
        {'h', {g_104, {2,5,0,0}, 2}},
        {'i', {g_105, {2,2,0,0}, 2}},
        {'j', {g_106, {4,2,0,0}, 2}},
        {'k', {g_107, {2,2,2,0}, 3}},
        {'l', {g_108, {4,0,0,0}, 1}},
        {'m', {g_109, {2,5,5,0}, 3}},
        {'n', {g_110, {2,5,0,0}, 2}},
        {'o', {g_111, {9,0,0,0}, 1}},
        {'p', {g_112, {2,8,0,0}, 2}},
        {'q', {g_113, {2,8,0,0}, 2}},
        {'r', {g_114, {2,4,0,0}, 2}},
        {'s', {g_115, {10,0,0,0}, 1}},
        {'t', {g_116, {4,2,0,0}, 2}},
        {'u', {g_117, {5,2,0,0}, 2}},
        {'v', {g_118, {3,0,0,0}, 1}},
        {'w', {g_119, {5,0,0,0}, 1}},
        {'x', {g_120, {2,2,0,0}, 2}},
        {'y', {g_121, {3,2,0,0}, 2}},
        {'z', {g_122, {4,0,0,0}, 1}},
        {'0', {g_48, {9,2,0,0}, 2}},
        {'1', {g_49, {3,2,0,0}, 2}},
        {'2', {g_50, {7,0,0,0}, 1}},
        {'3', {g_51, {6,6,0,0}, 2}},
        {'4', {g_52, {2,2,2,0}, 3}},
        {'5', {g_53, {9,0,0,0}, 1}},
        {'6', {g_54, {12,0,0,0}, 1}},
        {'7', {g_55, {3,2,0,0}, 2}},
        {'8', {g_56, {8,8,0,0}, 2}},
        {'9', {g_57, {12,0,0,0}, 1}},
        {' ', {g_32, {0,0,0,0}, 0}},
        {'-', {g_45, {2,0,0,0}, 1}},
        {'.', {g_46, {2,0,0,0}, 1}},
        {':', {g_58, {2,2,0,0}, 2}},
        {'/', {g_47, {2,0,0,0}, 1}},
        {'(', {g_40, {5,0,0,0}, 1}},
        {')', {g_41, {5,0,0,0}, 1}},
        {'+', {g_43, {2,2,0,0}, 2}},
        {'%', {g_37, {2,5,5,0}, 3}},
        {'_', {g_95, {2,0,0,0}, 1}},
        {'!', {g_33, {2,2,0,0}, 2}},
        {'?', {g_63, {7,2,0,0}, 2}},
        {',', {g_44, {2,0,0,0}, 1}},
        {'[', {g_91, {4,0,0,0}, 1}},
        {']', {g_93, {4,0,0,0}, 1}},
        {'>', {g_62, {3,0,0,0}, 1}},
        {'<', {g_60, {3,0,0,0}, 1}},
        {'=', {g_61, {2,2,0,0}, 2}},
        {'$', {g_36, {10,2,0,0}, 2}},
        {'*', {g_42, {2,2,2,0}, 3}},
        {'#', {g_35, {2,2,2,2}, 4}},
        {'@', {g_64, {14,0,0,0}, 1}},
        {'&', {g_38, {10,0,0,0}, 1}},
        {'\'', {g_39, {2,0,0,0}, 1}},
        {'"', {g_34, {2,2,0,0}, 2}},
        {';', {g_59, {2,2,0,0}, 2}},
        {'~', {g_126, {4,0,0,0}, 1}},
        {'|', {g_124, {2,0,0,0}, 1}},
        {'\\', {g_92, {2,0,0,0}, 1}},
    };
    auto it = f.find(c);
    if (it != f.end()) return &it->second;
    auto sp = f.find(' '); return &sp->second;
}

float g_font_scale = 1.0f;  // accessibility: --font-scale / +/- keys

[[maybe_unused]] float text_width(float scale, const std::string& text) {
    float units = 0;
    for (char c : text) units += char_advance(c);
    return units * std::max(scale, kTextFloor) * g_font_scale;
}
// Cycle 219 clarity: every panel line is either wrapped or ends in an

float g_cur_color[4] = {1, 1, 1, 1};
inline void tracked_color3(float r, float g, float b) {
    g_cur_color[0] = r; g_cur_color[1] = g; g_cur_color[2] = b; g_cur_color[3] = 1;
    glColor3f(r, g, b);
}
inline void tracked_color4(float r, float g, float b, float a) {
    g_cur_color[0] = r; g_cur_color[1] = g; g_cur_color[2] = b; g_cur_color[3] = a;
    glColor4f(r, g, b, a);
}
#define glColor3f tracked_color3
#define glColor4f tracked_color4

void draw_text(float x, float y, float scale_in, const std::string& text) {
    // Cycle 220 font: consistent stroke weight (~1/6.5 of cap height,
    // quantized to quarter pixels so every glyph shares one weight),
    // pixel-snapped origin, and a centered dark halo + soft fringe
    // instead of the old 1px offset shadow -- the offset copy was what
    // made small text look blurred/doubled. The fringe pass (wider,
    // low alpha, same center) gives an anti-aliased feel on diagonals
    // for two extra quad passes; no shaders/textures/font files.
    float scale = std::max(scale_in, kTextFloor) * g_font_scale;
    float width = std::max(1.15f, std::round(scale * 0.86f * 4.0f) / 4.0f);  // cycle231 crisper core
    if (scale > 2.2f) width = scale * 0.80f;  // display sizes: less slab
    GLfloat saved[4] = {g_cur_color[0], g_cur_color[1], g_cur_color[2], g_cur_color[3]};
    // Pass 0: dark halo (separation from busy 3D behind text).
    // Pass 1: soft fringe in the text color (AA feel).
    // Pass 2: crisp core at full color/alpha.
    for (int pass = 0; pass < 3; ++pass) {
        float pw = pass == 0 ? width + 0.7f : pass == 1 ? width + 0.35f : width;
        if (pass == 0) glColor4f(0.0f, 0.0f, 0.0f, 0.35f * saved[3]);
        else if (pass == 1) glColor4f(saved[0], saved[1], saved[2], 0.10f * saved[3]);
        else glColor4fv(saved);
        glBegin(GL_QUADS);
        float cx = std::round(x);
        float base_y = std::round(y);
        for (char raw : text) {
            const StrokeGlyph* glyph = stroke_glyph(raw);
            const float* pts = glyph->pts;
            for (int line = 0; line < glyph->lines; ++line) {
                int n = glyph->counts[line];
                for (int i = 0; i + 1 < n; ++i) {
                    // +0.15 centers the 5-wide glyph in the 6.3 cell.
                    float x1 = cx + (pts[0] + 0.15f) * scale, y1 = base_y + pts[1] * scale;
                    float x2 = cx + (pts[2] + 0.15f) * scale, y2 = base_y + pts[3] * scale;
                    float dx = x2 - x1, dy = y2 - y1;
                    float len = std::sqrt(dx * dx + dy * dy);
                    if (len < 0.01f) {  // dot: square at stroke weight
                        float h = pw * 0.55f;
                        glVertex2f(x1 - h, y1 - h); glVertex2f(x1 + h, y1 - h);
                        glVertex2f(x1 + h, y1 + h); glVertex2f(x1 - h, y1 + h);
                    } else {
                        float nx = -dy / len * pw * 0.5f;
                        float ny = dx / len * pw * 0.5f;
                        // Round-ish joints: extend ends by half width
                        // and stamp a joint square at each vertex so
                        // corners never pinch thinner than straights.
                        float ex = dx / len * pw * 0.5f;
                        float ey = dy / len * pw * 0.5f;
                        glVertex2f(x1 - ex + nx, y1 - ey + ny);
                        glVertex2f(x2 + ex + nx, y2 + ey + ny);
                        glVertex2f(x2 + ex - nx, y2 + ey - ny);
                        glVertex2f(x1 - ex - nx, y1 - ey - ny);
                        float h = pw * 0.42f;
                        glVertex2f(x1 - h, y1 - h); glVertex2f(x1 + h, y1 - h);
                        glVertex2f(x1 + h, y1 + h); glVertex2f(x1 - h, y1 + h);
                    }
                    pts += 2;
                }
                if (n > 0) pts += 2;  // last point of the polyline
            }
            cx += char_advance(raw) * scale;
        }
        glEnd();
    }
    g_cur_color[0] = saved[0]; g_cur_color[1] = saved[1];
    g_cur_color[2] = saved[2]; g_cur_color[3] = saved[3];
    glColor4fv(saved);
}

