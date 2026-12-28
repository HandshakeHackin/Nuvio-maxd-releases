// Render the native QR overlay with Mesa using the console's drawing code.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "overlays.hpp"
#include "../update/core.hpp"
#include "../gl/install_source.hpp"
#include "detail.hpp"
#include "player.hpp"
#include "game_panel.hpp"
#include "pick_for_me.hpp"
#include "settings.hpp"
#include "person.hpp"
#include "i18n.hpp"
#include "age_ratings.hpp"
#include "build_integrity_text.hpp"
#include "start_page.hpp"
#include "free_tv.h"
#include "board.hpp"
#include "search_keyboard_draw.hpp"
#include "search_keyboard_view.hpp"
#include <cassert>
#include "live_refresh.hpp"
#include "top_navigation.hpp"
#include "library.hpp"
#include "addons.hpp"
#include <cmath>
#include <fstream>
#include "dynamic_font.hpp"
#include "gfx/renderer.hpp"
#include "qrcodegen.h"
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GL/glcorearb.h>
#include <cstdio>
#include <string>
#include <vector>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

int main(int argc, char** argv) {
    if (argc != 3 && argc != 4) return 2;
    std::string mode = argc == 4 ? argv[3] : "login";
    for(const auto& locale:sx::i18n::locales()){const std::string prefix=std::string(locale.code)+"-";if(mode.starts_with(prefix)){sx::i18n::set_language(locale.code);mode=mode.substr(prefix.size());break;}}
    const std::string preview_name=argc==4?argv[3]:"login";
    auto get_display = reinterpret_cast<PFNEGLGETPLATFORMDISPLAYEXTPROC>(eglGetProcAddress("eglGetPlatformDisplayEXT"));
    EGLDisplay display = get_display(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, nullptr);
    if (!eglInitialize(display, nullptr, nullptr) || !eglBindAPI(EGL_OPENGL_API)) return 3;
    const EGLint attrib[]{EGL_CONTEXT_MAJOR_VERSION, 4, EGL_CONTEXT_MINOR_VERSION, 5,
        EGL_CONTEXT_OPENGL_PROFILE_MASK, EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT, EGL_NONE};
    EGLContext context = eglCreateContext(display, EGL_NO_CONFIG_KHR, EGL_NO_CONTEXT, attrib);
    if (context == EGL_NO_CONTEXT || !eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, context)) return 4;
    hui::gfx::Renderer renderer;
    if (!renderer.init()) return 5;
    sx::UiFonts font_data; hui::ui::Fonts fonts; sx::Icons icons;
    const std::string root = argv[1];
    if (!sx::load_ui_fonts(renderer, root + "/app/fonts", root + "/third_party/hui/assets/fonts", &font_data, &fonts)) return 6;
    if(!font_data.regular.has_glyph(0x4e2d) || !font_data.regular.has_glyph(0x65e5) || !font_data.regular.has_glyph(0xac00) || !font_data.regular.has_glyph(0x0e01)) return 8;
    sx::SignInState state;
    state.link = "nuvio.tv/link"; state.code = "ABCD-EF";
    state.status = sx::i18n::tr("Waiting for approval on your phone...");
    std::uint8_t temp[qrcodegen_BUFFER_LEN_MAX], qr[qrcodegen_BUFFER_LEN_MAX];
    if (!qrcodegen_encodeText("https://nuvio.tv/link?code=ABCD-EF", temp, qr, qrcodegen_Ecc_MEDIUM,
        1, 20, qrcodegen_Mask_AUTO, true)) return 7;
    state.qr_size = qrcodegen_getSize(qr); state.qr_modules.resize(state.qr_size * state.qr_size);
    for (int y = 0; y < state.qr_size; ++y) for (int x = 0; x < state.qr_size; ++x)
        state.qr_modules[y * state.qr_size + x] = qrcodegen_getModule(qr, x, y);
    hui::gfx::DrawList list;
    bool iptv_visible=argc==4 && (std::string(argv[3])=="iptv"||std::string(argv[3])=="iptv-search");
    bool torrents_visible=argc==4 && std::string(argv[3]).starts_with("torrents");
    bool media_visible=argc==4 && std::string(argv[3])=="torrents-all";
    bool sports_visible=argc==4 && std::string(argv[3]).starts_with("sports-") && std::string(argv[3])!="sports-settings-off";
    if(argc==4 && std::string(argv[3])=="sports-all-nav"){media_visible=true;torrents_visible=true;iptv_visible=true;}
    iptv_visible=iptv_visible||media_visible;
    if(mode.starts_with("top-navigation"))iptv_visible=media_visible=torrents_visible=sports_visible=true;
    sx::Env env{fonts,icons,"21:45",&iptv_visible,&media_visible,&torrents_visible,&sports_visible};
    const auto artwork = [&](int w, int h, float tint) {
        std::vector<std::uint8_t> px(static_cast<std::size_t>(w)*h*4);
        for (int y=0;y<h;++y) for (int x=0;x<w;++x) {
            const float fx=static_cast<float>(x)/w, fy=static_cast<float>(y)/h;
            const float ridge=0.5f+0.1f*std::sin(fx*13+tint)+0.07f*std::sin(fx*27);
            const bool hill=fy>ridge;
            const auto i=(static_cast<std::size_t>(y)*w+x)*4;
            px[i]=static_cast<std::uint8_t>(hill ? 18+fy*20 : 34+fy*80+tint*10);
            px[i+1]=static_cast<std::uint8_t>(hill ? 28+fy*24 : 72+fy*90);
            px[i+2]=static_cast<std::uint8_t>(hill ? 38+fy*32 : 105+fy*65);
            px[i+3]=255;
        }
        return renderer.batch().create_texture(w,h,px.data());
    };
    const auto backdrop_texture=artwork(1920,1080,0);
    const auto poster_texture=artwork(480,720,3);
    if(mode=="controller-mapping"||mode=="controller-actions"){
        std::ifstream input(root+"/test-output/controller-mappings/previews.json");nlohmann::json scenes;input>>scenes;
        const auto& scene=scenes.at(std::string(sx::i18n::current().code)+"-"+mode);sx::DropdownState d;
        d.title=scene.at("title").get<std::string>();d.message=scene.at("message").get<std::string>();d.options=scene.at("options").get<std::vector<std::string>>();d.selected=scene.at("selected").get<int>();d.wide=scene.value("wide",false);
        sx::draw_dropdown(list,env,d,1);
    }else if(mode=="controller-mapped-hints"){
        sx::ControlHints hints;hints.active=true;for(size_t n=0;n<hints.buttons.size();++n)hints.buttons[n]=hui::ui::Button(n);
        hints.buttons[size_t(hui::ui::Button::triangle)]=hui::ui::Button::square;hints.buttons[size_t(hui::ui::Button::square)]=hui::ui::Button::triangle;
        env.control_hints=&hints;sx::PlayerUi player(env);player.state.title="Sample movie";player.snap();player.draw(list);env.control_hints=nullptr;
    }else if(mode=="controller-top-nav"){
        sx::ControlHints hints;hints.active=true;for(size_t n=0;n<hints.buttons.size();++n)hints.buttons[n]=hui::ui::Button(n);
        hints.buttons[size_t(hui::ui::Button::triangle)]=hui::ui::Button::l1;hints.buttons[size_t(hui::ui::Button::l1)]=hui::ui::Button::triangle;
        bool top=true;env.top_navigation=&top;env.control_hints=&hints;
        sx::BoardContent content;sx::Row row;row.key="sample";row.title=sx::i18n::tr("Movies");sx::Title movie;movie.name="Sample movie";movie.poster=poster_texture;row.items.push_back(movie);content.rows.push_back(row);
        sx::Board page(env);page.set_content(&content);page.enter();hui::InputFrame idle;for(int n=0;n<90;++n)page.update(idle,1.f/60);hui::gfx::BackdropSpec backdrop;page.draw(list,backdrop);
        sx::draw_top_navigation(list,env,sx::Page::board,0,true);env.top_navigation=nullptr;env.control_hints=nullptr;
    }else if(mode=="search-field-focus"){
        sx::BoardContent content;sx::Row row;row.key="sample";row.title=sx::i18n::tr("Movies");sx::Title movie;movie.name="Sample movie";movie.poster=poster_texture;row.items.push_back(movie);content.rows.push_back(row);
        sx::Board page(env);page.set_content(&content);page.enter();hui::InputFrame idle;for(int n=0;n<90;++n)page.update(idle,1.f/60);hui::gfx::BackdropSpec backdrop;page.draw(list,backdrop);
        list.rounded_rect({0,112,1920,968},0,hui::gfx::Color::rgb(0x000000,.35f));list.rounded_rect({0,0,1920,112},0,sx::theme::ground);sx::draw_topbar(list,env,true,1,nullptr,0,sx::i18n::tr("Search · press OK"));
    }else if(mode.starts_with("pick-for-me")){
        bool visible=true;if(mode=="pick-for-me-sports")env.sports_visible=&visible;if(mode=="pick-for-me-all-nav")env.downloads_visible=env.sports_visible=env.torrents_visible=env.iptv_visible=env.media_servers_visible=&visible;
        sx::PickContent content;content.filters={{sx::i18n::tr("Movie source"),sx::i18n::tr("Discover")},{sx::i18n::tr("Genre"),sx::i18n::tr("Any genre")},{sx::i18n::tr("Era"),sx::i18n::tr("All time")},{sx::i18n::tr("Maximum age rating (US)"),"PG-13"},{sx::i18n::tr("Skip known watched movies"),sx::i18n::tr("On")}};
        content.status=sx::i18n::tr("Choose a source and filters, then pick a movie. Watched filtering uses this profile's known history.");
        content.busy=mode=="pick-for-me-busy";content.has_pick=mode=="pick-for-me-result";
        if(mode=="pick-for-me-empty")content.status=sx::i18n::tr("No matching movie found in this search. Try again, reset filters or choose another list.");
        if(content.has_pick){content.movie.id="tt-fixture";content.movie.name="The Long Way Home";content.movie.type="movie";content.movie.year="2024";content.movie.certification="US PG-13";content.movie.synopsis=sx::i18n::tr("A chance encounter turns a quiet journey into an unexpected adventure.");content.movie.poster=poster_texture;content.status=sx::i18n::tr("View the movie to choose a source, or pick again. Availability depends on your addons.");}
        sx::PickForMe page(env);page.set_content(&content);page.enter();hui::InputFrame idle;for(int n=0;n<90;++n)page.update(idle,1.0f/60);hui::gfx::BackdropSpec backdrop;page.draw(list,backdrop);
        env.downloads_visible=env.sports_visible=env.torrents_visible=env.iptv_visible=env.media_servers_visible=nullptr;
    }else if(mode=="game-panel"||mode=="game-panel-stats"||mode=="game-panel-hidden"){
        list.image(backdrop_texture,{0,0,1920,1080},hui::gfx::kFullUv,hui::gfx::Color::rgb(0xffffff));
        sx::PlayerUi player(env);player.state.title="Toronto Raptors vs Los Angeles Lakers";player.state.game_available=true;player.snap();player.draw(list);
        sx::sports::GamePanel panel;panel.open=true;panel.title=player.state.title;panel.game.score="Raptors 75 · Lakers 72";panel.game.status="3rd quarter · 4:20";panel.hide_scores=mode=="game-panel-hidden";panel.tab=mode=="game-panel-stats"?1:0;
        panel.game.sections[0]={{"4:20","Lakers · Three-point basket"},{"5:02","Raptors · Substitution"},{"5:14","Lakers · Timeout"}};
        panel.game.sections[1]={{"Raptors · Points","75"},{"Lakers · Points","72"},{"Raptors · Field goals","29 / 58"},{"Lakers · Field goals","28 / 61"},{"Raptors · Rebounds","33"},{"Lakers · Rebounds","29"}};
        sx::draw_game_panel(list,env,panel);
    }else if(mode=="downloads"){
        bool visible=true;env.downloads_visible=&visible;env.sports_visible=&visible;env.torrents_visible=&visible;env.iptv_visible=&visible;env.media_servers_visible=&visible;
        sx::AddonsContent content;sx::Addon header;header.name=sx::i18n::tr("Downloads");header.initial="D";header.version="3.40 GB / 20.00 GB";header.description=sx::i18n::tr("Movies and episodes saved on this PS5. Keep Max'd open until downloads finish.");content.items.push_back(header);
        for(const auto& pair:std::vector<std::pair<std::string,std::string>>{{"A Quiet Evening","Ready offline"},{"The Journey · S2 E3","Downloading"},{"Night Skies","Interrupted"},{"Tomorrow’s Adventure","Queued"}}){sx::Addon row;row.name=pair.first;row.initial=row.name.substr(0,1);row.version=std::string(sx::i18n::tr(pair.second.c_str()))+" · 1.70 GB";row.description=sx::i18n::tr("Select to play offline, cancel or delete.");row.colour=pair.second=="Ready offline"?0x138b69:0x334b75;content.items.push_back(row);}
        sx::Addons page(env,sx::Page::downloads);page.set_content(&content);page.enter();hui::InputFrame idle;for(int n=0;n<90;++n)page.update(idle,1.0f/60);hui::gfx::BackdropSpec backdrop;page.draw(list,backdrop);
        env.downloads_visible=env.sports_visible=env.torrents_visible=env.iptv_visible=env.media_servers_visible=nullptr;
    }else if(mode=="offline-downloads"){
        sx::DropdownState d;d.title=sx::i18n::tr("Offline downloads");
        d.options={sx::i18n::tr("Play saved downloads"),sx::i18n::tr("Retry profiles"),sx::i18n::tr("Cancel")};
        d.message=sx::i18n::tr("Play saved movies and episodes from the last unlocked profile on this PS5.");
        sx::draw_dropdown(list,env,d,1);
    }else if(mode=="download-queue"){
        sx::DropdownState d;d.title=sx::i18n::tr("Download queue");d.options={sx::i18n::tr("Resume queue"),sx::i18n::tr("Download storage limit")};
        d.message=sx::i18n::tr("Download queue: select sources for movies or episodes; files download one at a time.");sx::draw_dropdown(list,env,d,1);
    }else if(mode=="download-subtitles"){
        sx::DropdownState d;d.title=sx::i18n::tr("Save subtitles");d.options={"English · OpenSubtitles","Arabic · OpenSubtitles","Japanese · OpenSubtitles","Korean · OpenSubtitles"};
        d.message=sx::i18n::tr("Save subtitle files from Downloads before going offline.");sx::draw_dropdown(list,env,d,1);
    }else if(mode=="download-confirm"){
        sx::DropdownState d;d.title=sx::i18n::tr("Save video offline");d.options={sx::i18n::tr("Download video"),sx::i18n::tr("Cancel")};d.message="The Journey · S2 E3 · 1.70 GB\n"+std::string(sx::i18n::tr("Movies and episodes saved on this PS5. Keep Max'd open until downloads finish."));sx::draw_dropdown(list,env,d,1);
    }else if(mode=="playlist-refresh") {
        sx::DropdownState d;d.title=sx::i18n::tr("Channel list auto-refresh");d.active=d.selected=3;d.wide=true;
        for(const auto& choice:sx::live_refresh::choices)d.options.emplace_back(sx::i18n::tr(choice.label));
        d.message=sx::i18n::tr("Refresh loaded free and personal channel lists while Max'd is open. Waits during playback and menus. Failed downloads keep the last working list. Guide updates are separate.");
        sx::draw_dropdown(list,env,d,1);
    }else if(mode.starts_with("search-keyboard")||mode=="top-navigation"||mode=="top-navigation-last") {
        if(mode.starts_with("search-keyboard")){
            sx::search_keyboard::State entry;entry.title=sx::i18n::tr("Search movies, series and more");entry.language=sx::search_keyboard::language_index(mode=="search-keyboard-he"?"he":mode=="search-keyboard-th"?"th":mode=="search-keyboard-ko"?"ko":sx::i18n::code());entry.text=entry.language==4?"שלום":entry.language==5?"العربية":entry.language==7?"ภาษาไทย":entry.language==9?"한국어":"Dune";entry.status=sx::i18n::tr("From your configured catalogs");entry.suggestions={{"tt1","movie","Dune: Part Two","2024"},{"tt2","series","Dune: Prophecy","2024"}};entry.row=2;entry.col=4;
            if(mode=="search-keyboard-abc")entry.preferences.layout=sx::search_keyboard::Layout::alphabetical;
            if(mode=="search-keyboard-custom")entry.preferences.shortcuts={sx::search_keyboard::Shortcut::erase,sx::search_keyboard::Shortcut::shift,sx::search_keyboard::Shortcut::none,sx::search_keyboard::Shortcut::next_language,sx::search_keyboard::Shortcut::space};
            bool reduced=false;
            if(mode=="search-keyboard-caret-empty")entry.text="";
            if(mode=="search-keyboard-caret-space"||mode=="search-keyboard-caret-hidden"||mode=="search-keyboard-caret-reduced")entry.text="Dune ";
            if(mode=="search-keyboard-caret-long")entry.text=std::string(127,'W')+" ";
            if(mode=="search-keyboard-caret-ar"){entry.language=sx::search_keyboard::language_index("ar");entry.text="العربية ";}
            if(mode=="search-keyboard-caret-mixed")entry.text="Movie שלום";
            if(mode=="search-keyboard-caret-cjk"){entry.text.clear();for(int n=0;n<40;++n)entry.text+="中文 ";}
            if(mode=="search-keyboard-caret-ko"){entry.text.clear();for(int n=0;n<30;++n)entry.text+="한국어 ";}
            if(mode=="search-keyboard-caret-hidden"||mode=="search-keyboard-caret-reduced")entry.caret_seconds=.75f;
            reduced=mode=="search-keyboard-caret-reduced";
            const auto original=entry.text;
            const auto view=sx::search_keyboard::viewport(entry.text,1690,
                [&](std::string_view s){return fonts.semibold.measure(s,34);},
                [&](std::string_view s){return fonts.semibold.font->measure_visual(s,34);});
            sx::draw_search_keyboard(list,env,entry,reduced);
            if(mode.starts_with("search-keyboard-caret-")){
                assert(entry.text==original && view.caret>=0 && view.caret<=1690);
                assert(fonts.semibold.measure(view.text,34)<=1690.1f);
                int caret_count=0;
                for(const auto& shape:list.instances())if(shape.rect[1]==146&&shape.rect[2]==3&&shape.rect[3]==42){
                    ++caret_count;assert(std::abs(shape.rect[0]-(110+view.caret))<.01f);
                }
                assert(caret_count==(entry.caret_visible(reduced)?1:0));
                if(mode=="search-keyboard-caret-space")assert(view.caret>fonts.semibold.measure("Dune",34));
                if(mode=="search-keyboard-caret-ar")assert(view.caret==0);
                if(mode=="search-keyboard-caret-long")assert(view.clipped&&view.text.back()==' ');
            }
        }else{
            bool top=true;sx::Env top_env=env;top_env.top_navigation=&top;
            sx::BoardContent content;sx::Row row;row.key="fixture";row.title=sx::i18n::tr("Movies");
            for(const auto* name:{"Dune: Part Two","The Wild Robot","A Quiet Place","The Creator","Arrival","Interstellar"}){sx::Title title;title.id=name;title.type="movie";title.name=name;title.year="2024";title.poster=poster_texture;title.backdrop=backdrop_texture;row.items.push_back(title);}
            content.rows.push_back(row);sx::Board page(top_env);page.set_content(&content);page.enter();hui::InputFrame idle;
            for(int n=0;n<120;++n)page.update(idle,1.0f/60);hui::gfx::BackdropSpec backdrop;page.draw(list,backdrop);
            sx::draw_top_navigation(list,top_env,sx::Page::board,mode=="top-navigation-last"?10:1,true);
        }
    }else if(mode=="free-tv-disclaimer") {
        sx::DropdownState d;d.title=sx::i18n::tr("Free live TV disclaimer");d.wide=true;
        d.options={sx::i18n::tr("Cancel"),sx::i18n::tr("I understand — enable free TV")};d.selected=d.active=0;d.message=sx::i18n::tr(free_tv::disclaimer);
        // The complete notice must fit the real overlay, without its ellipsis
        // fallback, in every selectable menu language.
        if(fonts.regular.font->wrap(d.message,26.0f,772.0f).size()>12)return 15;
        sx::draw_dropdown(list,env,d,1);
    } else if(mode=="free-tv-countries") {
        sx::DropdownState d;d.title=sx::i18n::tr("Free TV countries");d.wide=true;d.active=-1;d.selected=5;
        d.message=sx::i18n::tr("Cross: toggle countries. Square: apply. Circle: cancel.");
        d.options={sx::i18n::tr("Apply"),sx::i18n::tr("Select all"),sx::i18n::tr("Clear selection"),sx::i18n::tr("Cancel"),"Canada","Germany","United Kingdom","United States"};
        d.checked={false,false,false,false,true,true,false,true};
        if(fonts.regular.font->wrap(d.message,26.0f,772.0f).size()>3)return 16;
        sx::draw_dropdown(list,env,d,1);
    } else if(mode=="free-tv-settings") {
        sx::SettingsContent content;
        const char* labels[]={"Unified TV guide","Free live TV","Free TV countries","Open free live TV"};
        const char* help[]={"Browse your IPTV sources and enabled free channels together. Source names identify each channel.","Watch free public channels without an IPTV subscription. Optional for this profile.","Choose one or more countries for the free channel list.","Read the disclaimer and enable Free live TV first."};
        for(int i=0;i<4;++i){sx::SettingRow row;row.category="Live TV";row.label=sx::i18n::tr(labels[i]);row.help=sx::i18n::tr(help[i]);row.kind=i==1?sx::SettingRow::Kind::toggle:i==2?sx::SettingRow::Kind::value:sx::SettingRow::Kind::action;if(i==2){row.value=sx::i18n::tr("{count} countries selected");row.value.replace(row.value.find("{count}"),7,"3");}content.rows.push_back(row);}
        sx::Settings settings(env);settings.set_content(&content);settings.enter();hui::InputFrame input;input.nav=hui::Direction::down;settings.update(input,1.0f/60);input.nav=hui::Direction::none;input.pressed=hui::action_bit(hui::Action::confirm);settings.update(input,1.0f/60);input.pressed=0;
        for(int i=0;i<120;++i)settings.update(input,1.0f/60);
        hui::gfx::BackdropSpec backdrop;settings.draw(list,backdrop);
    } else if(mode=="start-page"||mode=="channel-options"||mode=="backup-channels"||mode=="hidden-channels") {
        sx::DropdownState d;d.active=-1;
        if(mode=="start-page") {
            d.title=sx::i18n::tr("Open Max'd on");
            for(const auto& choice:sx::start_page::choices)d.options.emplace_back(sx::i18n::tr(choice.label));
            d.active=d.selected=3;
            d.message=sx::i18n::tr("Choose the page to open after selecting this profile. Disabled Sports falls back to Home. Playback does not start automatically.");
        } else if(mode=="channel-options") {
            d.title="My news";
            d.options={sx::i18n::tr("Watch channel"),sx::i18n::tr("Rename channel"),sx::i18n::tr("Hide channel"),sx::i18n::tr("Backup channels"),sx::i18n::tr("Live TV sources & filters")};
        } else if(mode=="backup-channels") {
            d.title=sx::i18n::tr("Backup channels");d.options={"News FHD · News","News SD · News"};
            d.message=sx::i18n::tr("Choose another copy from the current playlist. Hidden channels are included. Playback changes only after you choose a channel.");
        } else {
            d.title=sx::i18n::tr("Hidden channels");d.options={sx::i18n::tr("Show all hidden channels"),"My news","Family TV"};
            d.message=sx::i18n::tr("Select a channel to show it again. Up to 200 are listed; Show all restores every hidden channel in this playlist.");
        }
        sx::draw_dropdown(list,env,d,1);
    }
    else if(mode=="integrity-warning"||mode=="integrity-credits"||mode=="integrity-verified") {
        sx::DropdownState d;d.wide=true;d.active=-1;
        if(mode=="integrity-warning") {
            d.title=sx::i18n::tr("Unverified build");d.options={sx::i18n::tr("Continue")};d.message=sx::integrity_warning();
        }else{
            d.title=sx::i18n::tr("Build authenticity & credits");d.options={sx::i18n::tr("Recheck release files"),sx::i18n::tr("Close")};d.selected=1;
            d.message=sx::integrity_credits(mode=="integrity-verified"?build_integrity::Status::verified:build_integrity::Status::unverified);
        }
        sx::draw_dropdown(list,env,d,1);
    }
    else if(mode=="age-country") {
        sx::DropdownState d;d.title=sx::i18n::tr("Age-rating country");
        for(const auto& country:age_ratings::countries)d.options.push_back(std::string(country.code)+" — "+sx::i18n::tr(country.name));
        d.selected=d.active=int(age_ratings::country_index("ES"));sx::draw_dropdown(list,env,d,1);
    }
    else if(mode.starts_with("age-")) {
        sx::DetailContent content;content.series=mode=="age-series";
        content.title.name=content.series?"A series with age certification":"A movie with age certification";
        content.title.year="2026";content.title.runtime="2h 08m";content.title.genres="Drama, Adventure";
        content.title.imdb="8.2";content.title.poster=poster_texture;
        content.certifications={{"ES","12"},{"US",content.series?"TV-14":"PG-13"}};
        if(mode=="age-missing")content.certifications.clear();
        content.title.certification=age_ratings::badge(content.certifications,mode=="age-fallback"?"GB":"ES");
        content.title.synopsis="Published certifications are displayed with their country. Missing certifications do not create a badge.";
        if(content.series){content.seasons={"Season 1"};content.episodes={{1,"An episode","52m","A synopsis",false,0,poster_texture}};}
        sx::Detail page(env);page.set_content(&content);hui::InputFrame in;
        for(int n=0;n<120;++n)page.update(in,1.f/60);hui::gfx::BackdropSpec bg;page.draw(list,bg);
    }
    else if(mode=="title-actions"||mode=="title-actions-movie"||mode=="watched-confirm") {
        std::ifstream input(root+"/test-output/title-actions/previews.json");nlohmann::json scenes;input>>scenes;
        const auto& scene=scenes.at(mode);sx::DropdownState d;
        d.title=sx::i18n::tr(scene.at("title").get<std::string>());
        for(const auto& label:scene.at("options"))d.options.push_back(sx::i18n::tr(label.get<std::string>()));
        d.message=sx::i18n::tr(scene.at("message").get<std::string>());d.dialog=scene.at("dialog");
        if(mode=="watched-confirm")d.selected=1;
        sx::draw_dropdown(list,env,d,1);
    }
    else
    if(mode=="person" || mode=="person-last") {
        sx::PersonContent content;content.data.id="1";content.data.name="Alexandra Müller";content.data.photo="";content.photo=poster_texture;
        content.data.birthday="1974-03-12";content.data.birthplace="Berlin, Deutschland";content.data.deathday="2024-01-01";content.data.known_for="Acting";
        content.data.biography=sx::i18n::german()?"Eine kurze Biografie mit deutschen Umlauten: Ä, Ö, Ü und ß. Diese Vorschau prüft Bild, Lebensdaten und die Filmografie. Die Personenseite verwendet dieselben Schriften und dieselbe Steuerung wie die PS5-App.":"A short biography. This preview exercises portrait images, biographical facts, credits and controller focus using the production person page.";
        for(int i=0;i<18;++i){people::Credit c;c.id=std::to_string(i+1);c.type="movie";c.name=i==1?"Ein längerer Filmtitel mit mehreren Wörtern":"Film "+std::to_string(i+1);c.year="2025";content.data.movies.push_back(c);content.movies.push_back(poster_texture);if(i<10){c.type="series";c.name="Series "+std::to_string(i+1);content.data.series.push_back(c);content.series.push_back(poster_texture);}}
        sx::PersonPage page(env);page.set_content(&content);hui::InputFrame in;in.nav=hui::Direction::right;for(int n=0;n<(mode.ends_with("-last")?40:1);++n)page.update(in,1.f/60);in.nav=hui::Direction::none;for(int i=0;i<120;++i)page.update(in,1.f/60);hui::gfx::BackdropSpec bg;page.draw(list,bg);
    }
    else if(mode=="cast" || mode=="cast-last") {
        sx::DetailContent content;content.title.name="A title with cast & crew";content.title.synopsis="Public movie metadata stays separate from the interface language.";
        for(int i=0;i<16;++i)content.people.push_back({std::to_string(i+1),i==0?"Alexandra Müller":"Example Person "+std::to_string(i),i==0?"Director":"Character name","",poster_texture,i==0});
        sx::Detail page(env);page.set_content(&content);page.toggle_cast();hui::InputFrame in;in.nav=hui::Direction::right;for(int n=0;n<(mode.ends_with("-last")?40:1);++n)page.update(in,1.f/60);in.nav=hui::Direction::none;for(int i=0;i<120;++i)page.update(in,1.f/60);hui::gfx::BackdropSpec bg;page.draw(list,bg);
    }
    else if(mode=="language-picker") {
        sx::DropdownState d;d.title=sx::i18n::tr("Language");for(const auto& locale:sx::i18n::locales())d.options.emplace_back(locale.native_name);d.selected=d.active=int(sx::i18n::index(sx::i18n::code()));d.message=sx::i18n::tr("Some help and status messages may appear in English.");sx::draw_dropdown(list,env,d,1);
    }
    else if(mode=="language") {
        sx::SettingsContent content;sx::SettingRow row;row.category="App & Updates";row.label=sx::i18n::tr("Language");row.value=sx::i18n::native_name(sx::i18n::code());row.help=std::string(sx::i18n::tr("Use the app menus in your preferred language. Restart Max'd to apply."))+" "+sx::i18n::tr("Some help and status messages may appear in English.");content.rows.push_back(row);
        sx::Settings page(env);page.set_content(&content);page.enter();hui::InputFrame in;in.nav=hui::Direction::down;page.update(in,1.f/60);in.nav=hui::Direction::none;in.pressed=hui::action_bit(hui::Action::confirm);page.update(in,1.f/60);in.pressed=0;for(int i=0;i<120;++i)page.update(in,1.f/60);hui::gfx::BackdropSpec bg;page.draw(list,bg);
    }
    else if(mode=="usb-language") {
        sx::DropdownState d;d.title=sx::i18n::tr("USB access is restricted");d.options={sx::i18n::tr("Cancel"),sx::i18n::tr("Use USB reader helper")};d.selected=1;d.message=sx::i18n::tr("The reader runs with the existing payload loader's privileges to read USB playlists. Max'd stays sandboxed. Only a selected, validated playlist is saved privately to this profile.");sx::draw_dropdown(list,env,d,1);
    }
    else
    if(mode=="torrents"||mode=="torrents-all") {
        sx::AddonsContent content;
        const char* names[]={"Torrents & Magnet Hub","Enter Magnet or .torrent URL","Phone / PC Web Drop (QR Code)","Sample video.mkv"};
        const char* hints[]={"Choose cache size or rescan USB files","Paste a magnet, info hash or torrent URL","Pair temporarily, then confirm on this console","Resume 0:42 · Local .torrent"};
        for(int i=0;i<4;++i){sx::Addon a;a.name=names[i];a.version=i==0?"Cache: 6 GB · All sources":"";a.description=hints[i];a.types="Torrent streaming";a.initial=i==2?"QR":"BT";a.local=true;a.colour=0x7b5bf5;content.items.push_back(a);}
        sx::Addons page(env,sx::Page::torrents);page.set_content(&content);page.enter();hui::InputFrame input;
        for(int i=0;i<120;++i)page.update(input,1.f/60);hui::gfx::BackdropSpec bg;page.draw(list,bg);
    }
    else if(mode=="live-guide" || mode=="live-grid" || mode=="live-grid-future" || mode=="unified-guide") {
        sx::AddonsContent content;
        sx::Addon manage;manage.name="Live TV sources & filters";manage.version="Programme guide enabled";manage.description="Options: guide settings and XMLTV URL";manage.types="Live TV";content.items.push_back(manage);
        for(int i=0;i<3;++i){sx::Addon c;c.name=i==0?"News HD":i==1?"Sports":"Documentaries";c.version="Live TV";c.types="Live";c.initial="TV";c.programme_now=i==2?"Programme guide unavailable":"Now: 20:00 · Evening news and weather";c.programme_next=i==2?"X: watch channel":"Next: 20:30 · World headlines and a long programme title";content.items.push_back(c);}
        if(mode!="live-guide"){
            content.guide_grid=true;content.guide_now=1793536200;
            const auto start=content.guide_now/1800*1800;
            for(size_t i=1;i<content.items.size();++i)if(i!=3){
                auto& channel=content.items[i];channel.programmes={{start-600,start+1800,"News and weather around the world"},{start+1800,start+5400,"Live sports — championship coverage"},{start+5400,start+9000,"Documentary special"}};
            }
        }
        if(mode=="unified-guide") {
            content.guide_heading=sx::i18n::tr("Unified TV guide");content.items[1].source_label="Personal IPTV";content.items[2].source_label=sx::i18n::tr("Free live TV");content.items[3].source_label="USB playlist";
            content.items[0].name=sx::i18n::tr("Live TV sources & filters");content.items[0].types=sx::i18n::tr("All TV sources");content.items[0].description=sx::i18n::tr("Browse your IPTV sources and enabled free channels together. Source names identify each channel.");
            content.items[1].version="News · Personal IPTV";content.items[2].version=std::string("Sports · ")+sx::i18n::tr("Free live TV");content.items[3].version="Documentaries · USB playlist";
        }
        sx::Addons page(env,sx::Page::livetv);page.set_content(&content);page.enter();hui::InputFrame input;
        input.nav=hui::Direction::right;page.update(input,1.f/60);input.nav=hui::Direction::down;page.update(input,1.f/60);
        if(mode!="live-guide")assert(page.cursor_index()==1);
        if(mode=="live-grid-future"){input.nav=hui::Direction::right;for(int i=0;i<8;++i)page.update(input,1.f/60);}
        input.nav=hui::Direction::none;
        for(int i=0;i<120;++i)page.update(input,1.f/60);hui::gfx::BackdropSpec bg;page.draw(list,bg);
    }
    else if(mode=="series-updates") {
        sx::LibraryContent content;content.filters={{"Show","Series"},{"Sort","A-Z"},{"Search","Titles"}};content.count="3 titles";
        for(int i=0;i<3;++i){sx::Title t;t.name=i==0?"New episode available":i==1?"Still catching up":"Up to date";t.poster=poster_texture;t.new_episode=i<2?"New: S2 E3":"";if(i==1){t.progress=.4;t.badge="S2 E2";}content.items.push_back(t);}
        sx::Library page(env);page.set_content(&content);page.enter();hui::InputFrame input;
        for(int i=0;i<120;++i)page.update(input,1.f/60);hui::gfx::BackdropSpec bg;page.draw(list,bg);
    }
    else     if(mode=="library-search" || mode=="library-search-empty" || mode=="library-search-long") {
        sx::LibraryContent content;
        const std::string query=mode=="library-search-long" ? "A very long Library title query that should fit inside its search control" : "Horizon";
        content.filters={{"Show","All types"},{"Sort","A-Z"},{"Search",query},{"Clear","Search"}};
        content.count=mode=="library-search-empty" ? "0 of 128 titles" : "2 of 128 titles";
        content.status="No Library titles match. Edit Search or choose Clear Search.";
        if(mode!="library-search-empty")for(int i=0;i<2;++i){sx::Title t;t.id=std::to_string(i);t.name=i?"Beyond the Horizon":"The Last Horizon";t.poster=poster_texture;t.year="2025";content.items.push_back(t);}
        sx::Library page(env);page.set_content(&content);page.enter();hui::InputFrame input;
        input.nav=hui::Direction::up;page.update(input,1.f/60);input.nav=hui::Direction::right;
        page.update(input,1.f/60);page.update(input,1.f/60);input.nav=hui::Direction::none;
        for(int i=0;i<120;++i)page.update(input,1.f/60);
        hui::gfx::BackdropSpec bg;page.draw(list,bg);
    }
    else if(mode=="iptv"||mode=="iptv-search") {
        sx::LibraryContent catalog;catalog.heading="IPTV Library";
        catalog.notice="Movies and series from your IPTV service · Options: library controls";
        catalog.filters={{"Server","My Xtream Server"},{"Type","Movies"},{"Category","Recently added"},{"A–Z","All"}};
        if(mode=="iptv-search") {
            catalog.heading="IPTV Library · Saved search";
            catalog.notice="Saved movies and series across this profile’s providers";
            catalog.filters={{"Search","horizon"},{"A–Z","All"}};
        }
        catalog.count="8 titles · 1/1";
        for(int i=0;i<8;++i){sx::Title t;t.id="iptv:example:movies:"+std::to_string(i);
            t.name=std::vector<std::string>{"The Last Horizon","City After Dark","Wild Coast","The Long Way Home","Northbound","Another World","Deep Water","The Explorer"}[i];
            t.poster=poster_texture;t.year="2025";t.badge=mode=="iptv-search"?(i%2?"Series · Second provider":"Movie · My IPTV"):"Provider stream";if(i==0)t.progress=.35f;catalog.items.push_back(t);}
        sx::Library page(env,sx::Page::iptv);page.set_content(&catalog);page.enter();hui::InputFrame idle;
        for(int i=0;i<120;++i)page.update(idle,1.f/60);
        hui::gfx::BackdropSpec bg;page.draw(list,bg);
    }
    else if(mode=="sports-settings" || mode=="sports-settings-off") {
        std::ifstream input(root+"/test-output/sports-hub/scenes.json");nlohmann::json scenes;input>>scenes;
        sx::SettingsContent content;for(const auto& row:scenes.at(mode)){sx::SettingRow r;r.label=row.at("label");r.value=row.at("value");r.help=row.at("help");r.category=row.at("category");r.kind=sx::SettingRow::Kind(row.at("kind").get<int>());r.on=row.at("on");content.rows.push_back(r);}
        sx::Settings page(env);page.set_content(&content);page.enter();hui::InputFrame input_frame;input_frame.nav=hui::Direction::down;page.update(input_frame,1.f/60);input_frame={};input_frame.pressed=1u<<unsigned(hui::Action::confirm);page.update(input_frame,1.f/60);input_frame={};for(int i=0;i<120;++i)page.update(input_frame,1.f/60);hui::gfx::BackdropSpec bg;page.draw(list,bg);
    }
    else if(mode=="sports-hub" || mode=="sports-all-nav") {
        std::ifstream input(root+"/test-output/sports-hub/scenes.json");nlohmann::json scenes;input>>scenes;
        sx::AddonsContent content;for(const auto& row:scenes.at("sports-hub")) {sx::Addon a;a.name=row.at("name");a.version=row.at("version");a.description=row.at("description");a.types=row.at("types");a.initial=row.at("initial");content.items.push_back(a);}
        sx::Addons page(env,sx::Page::sports);page.set_content(&content);page.enter();hui::InputFrame idle;for(int i=0;i<120;++i)page.update(idle,1.f/60);hui::gfx::BackdropSpec bg;page.draw(list,bg);
    }
    else if(mode=="sports-menu" || mode=="sports-picker" || mode=="sports-teams" || mode=="sports-channels") {
        std::ifstream input(root+"/test-output/sports-hub/scenes.json");nlohmann::json scenes;input>>scenes;
        const auto& scene=scenes.at(mode);sx::DropdownState d;d.title=scene.at("title");d.message=scene.at("message");d.options=scene.at("options").get<std::vector<std::string>>();d.selected=0;
        sx::draw_dropdown(list,env,d,1);
    }
    else if(mode=="cloudstream-ports" || mode=="cloudstream-ports-last" || mode=="cloudstream-unavailable" || mode=="cloudstream-sources") {
        std::ifstream input(root+"/test-output/addon-sources/scenes.json");nlohmann::json scenes;input>>scenes;
        const auto& language=scenes.at(sx::i18n::code());
        if(mode=="cloudstream-sources") {
            sx::AddonsContent content;for(const auto& row:language.at("sources")) {
                sx::Addon a;a.name=row.at("name");a.version=row.at("version");a.description=row.at("description");a.types=row.at("types");a.initial=row.at("initial");content.items.push_back(a);
            }
            sx::Addons page(env);page.set_content(&content);page.enter();hui::InputFrame idle;
            for(int i=0;i<120;++i)page.update(idle,1.f/60);hui::gfx::BackdropSpec bg;page.draw(list,bg);
        } else {
            const auto& scene=language.at(mode=="cloudstream-unavailable"?"unavailable":"ports");sx::DropdownState d;
            d.title=scene.at("title");d.message=scene.at("message");d.options=scene.at("options").get<std::vector<std::string>>();
            d.danger=scene.at("danger");d.selected=mode=="cloudstream-ports-last"?int(d.options.size())-1:0;sx::draw_dropdown(list,env,d,1);
        }
    }
    else if(mode=="trailer-options" || mode=="trailer-phone") {
        std::ifstream input(root+"/test-output/trailer-options/scenes.json");nlohmann::json scenes;input>>scenes;
        if(mode=="trailer-options"){
            const auto& scene=scenes.at("options");sx::DropdownState d;d.title=sx::i18n::tr(scene.at("title").get<std::string>());d.message=sx::i18n::tr(scene.at("message").get<std::string>());d.wide=true;
            d.options=scene.at("options").get<std::vector<std::string>>();for(auto& option:d.options)option=sx::i18n::tr(option);sx::draw_dropdown(list,env,d,1);
        }else{
            const auto& scene=scenes.at("phone");state=sx::SignInState{};state.link_only=true;state.title=sx::i18n::tr(scene.at("title").get<std::string>());state.cancel_label=sx::i18n::tr(scene.at("cancel").get<std::string>());state.link=scene.at("link");state.qr_size=scene.at("qr_size");state.qr_modules=scene.at("modules").get<std::vector<std::uint8_t>>();sx::draw_sign_in(list,env,state,0,1);
        }
    }
    else if(mode=="source-preferences" || mode=="source-preferences-last") {
        std::ifstream input(root+"/test-output/source-preferences/ui-scenes.json");nlohmann::json scenes;input>>scenes;
        const auto& scene=scenes.at("source-preferences");sx::DropdownState d;d.title=scene.at("title");d.message=scene.at("message");d.options=scene.at("options").get<std::vector<std::string>>();d.selected=mode=="source-preferences-last"?int(d.options.size())-1:0;
        sx::draw_dropdown(list,env,d,1);
    }
    else if(mode=="torrent-resume" || mode=="torrent-settings" || mode=="playback-recovery" ||
            mode=="torrent-cache-location" || mode=="torrent-cache-location-last") {
        std::ifstream input(root+"/test-output/torrent-streaming/ui-scenes.json");nlohmann::json scenes;input>>scenes;
        const auto& scene=scenes.at(mode=="torrent-cache-location-last"?"torrent-cache-location":mode);sx::DropdownState d;
        d.title=sx::i18n::tr(scene.at("title").get<std::string>());
        d.message=sx::i18n::tr(scene.at("message").get<std::string>());d.wide=scene.value("wide",false);
        d.options=scene.at("options").get<std::vector<std::string>>();
        for(auto& option:d.options)option=sx::i18n::tr(option);
        d.selected=mode=="torrent-cache-location-last"?int(d.options.size())-1:0;
        if(mode.find("torrent-cache-location")==0 && fonts.regular.font->wrap(d.message,26.0f,772.0f).size()>3)return 22;
        sx::draw_dropdown(list,env,d,1);
    }
    else if(mode=="connection-health" || mode=="smart-channel-recovery" || mode=="live-timeshift-settings") {
        std::ifstream input(root+"/test-output/live-health-session/ui-scenes.json");nlohmann::json scenes;input>>scenes;
        const auto& scene=scenes.at(mode);sx::DropdownState d;d.title=sx::i18n::tr(scene.at("title").get<std::string>());
        d.message=scene.at("message");d.wide=scene.value("wide",false);d.options=scene.at("options").get<std::vector<std::string>>();
        for(auto& option:d.options)option=sx::i18n::tr(option);sx::draw_dropdown(list,env,d,1);
    }
    else if(mode=="diagnostic-summary") {
        std::ifstream input(root+"/test-output/torrent-streaming/ui-scenes.json");nlohmann::json scenes;input>>scenes;
        const auto& scene=scenes.at(mode);state.link_only=true;state.text_payload=true;state.title="Copy diagnostic summary";state.cancel_label="Close";
        state.link=scene.at("link");state.qr_size=scene.at("qr_size");state.qr_modules=scene.at("modules").get<std::vector<uint8_t>>();
        sx::draw_sign_in(list,env,state,0,1);
    }
    else if(mode=="torrent-buffer") {
        sx::LaunchState launch;launch.title="Example Episode · 4K";launch.subtitle="Starting the selected torrent file";launch.stage=2;launch.progress=.35;
        launch.stages={"Finding peers","Getting file information","Buffering video","Starting"};launch.peers="12";launch.speed="8.4 MB/s";launch.done="256 MB cached of 80 GB file";launch.ready="16 MB ready ahead · 3.5 s buffered";
        sx::draw_launch(list,env,launch,0,1);
    }
    else if(mode=="donation") {
        state.link_only=true;state.donation=true;state.title=sx::i18n::tr("Support on Ko-fi");state.link=sx::donation_link;state.cancel_label="Close";
        std::uint8_t temp[qrcodegen_BUFFER_LEN_MAX],donation_qr[qrcodegen_BUFFER_LEN_MAX];
        assert(qrcodegen_encodeText(sx::donation_url,temp,donation_qr,qrcodegen_Ecc_MEDIUM,qrcodegen_VERSION_MIN,20,qrcodegen_Mask_AUTO,true));
        state.qr_size=qrcodegen_getSize(donation_qr);state.qr_modules.resize(state.qr_size*state.qr_size);
        for(int y=0;y<state.qr_size;++y)for(int x=0;x<state.qr_size;++x)
            state.qr_modules[y*state.qr_size+x]=qrcodegen_getModule(donation_qr,x,y);
        sx::draw_sign_in(list,env,state,0,1);
    }
    else if(mode=="providers-middle" || mode=="providers-last") {
        sx::DropdownState d; d.title="Provider repository"; d.active=-1;
        for(int i=0;i<32;++i) d.options.push_back("Off: Provider "+std::to_string(i+1));
        d.options.push_back("Remove repository"); d.options.push_back("Cancel");
        d.selected=mode=="providers-last" ? 33 : 18;
        sx::draw_dropdown(list,env,d,1);
    }
    else if(mode=="remote-remap"||mode=="remote-learn"||mode=="remote-timeout") {
        std::ifstream input(std::string(argv[1])+"/test-output/remote-session/previews.json");nlohmann::json scenes;
        input>>scenes;const auto& scene=scenes.at(mode);sx::DropdownState d;
        d.title=scene.at("title").get<std::string>();d.message=scene.at("message").get<std::string>();d.options=scene.at("options").get<std::vector<std::string>>();
        sx::draw_dropdown(list,env,d,1);
    }
    else if(mode=="profile-pin") {
        sx::PinEntry entry;
        hui::InputFrame in;in.pressed=hui::action_bit(hui::Action::confirm);
        for(int i=0;i<4;++i) entry.input(in);
        sx::draw_pin_entry(list,env,entry);
    }
    else if(mode=="release-notes") sx::draw_release_notes(list,env,nuvio_update::current_version);
    else if(mode=="audio-output") {
        sx::DropdownState d;d.title="Audio output";d.options={"PCM","Auto (experimental)","Bitstream (experimental)"};
        d.message="Auto uses formats advertised by your HDMI receiver. Refused ports fall back to PCM. TrueHD and DTS-HD keep decoded lossless PCM.";
        sx::draw_dropdown(list,env,d,1);
    }
    else if(mode=="install-source" || mode=="store-update" || mode=="github-update") {
        sx::DropdownState d;
        d.title=mode=="install-source" ? "Install source" : "New release: 0.5.27";
        d.options=mode=="install-source" ? std::vector<std::string>{"Homebrew Store","GitHub / manual download","Not sure"} :
            mode=="store-update" ? std::vector<std::string>{"Close","Change install source"} :
            std::vector<std::string>{"Download update in app","GitHub update instructions","Later"};
        d.selected=mode=="install-source"?2:0;
        d.active=mode=="install-source"?2:-1;
        d.message=mode=="install-source" ? "We'll point update reminders to the place you chose. This choice stays on your PS5 and can be changed in Settings → Install source." :
            mode=="store-update" ? "Open Homebrew Store, find Nuvio Max'd, and check for an update. The store may publish it later than GitHub." :
            "Update from github.com/HandshakeHackin/Nuvio-maxd-releases/releases, or download the verified image here.";
        sx::draw_dropdown(list,env,d,1);
    }
    else if(mode=="subtitle-preview" || mode=="subtitle-preview-largest" || mode=="subtitle-preview-high-contrast" || mode=="settings-categories" || mode=="settings-lighting") {
        sx::SettingsContent content;
        content.subtitle_style=mode=="subtitle-preview-high-contrast" ? sx::SubtitleStyle{2,1,2,75} : sx::SubtitleStyle{};
        content.subtitle_size=mode=="subtitle-preview-largest" ? 4 : 1;
        sx::theme::set_high_contrast(mode=="subtitle-preview-high-contrast");
        hui::tween::reduced_motion=mode=="subtitle-preview-high-contrast";
        const char* labels[]={"Subtitle font","Subtitle colour","Subtitle effect","Subtitle background","D-pad seek interval","L1 / R1 seek interval","Next-episode countdown"};
        const char* values[]={"Bold","White","Outline","Off","10 s","60 s","10 s"};
        for(int i=0;i<7;++i) { sx::SettingRow row; row.label=labels[i]; row.value=values[i]; row.help="Choose your preferred style. The preview uses the same renderer as video playback."; row.subtitle_preview=i<4;content.rows.push_back(row); }
        if(mode=="subtitle-preview-high-contrast") { content.rows[0].value="Display";content.rows[1].value="Yellow";content.rows[2].value="Shadow";content.rows[3].value="75%"; }
        if(mode=="settings-categories" || mode=="settings-lighting") {
            content.rows.clear();
            const char* categories[]={"Video","Audio","Subtitles","Playback","Appearance & Lighting","Account & Services","Addons","Controls","App & Updates"};
            for(const auto* category:categories) {sx::SettingRow row;row.category=category;row.label="Options";content.rows.push_back(row);}
            auto& row=content.rows[4];row.label="Console light sync";row.kind=sx::SettingRow::Kind::toggle;row.on=true;
            row.help="Fade the console lights with the controller while Nuvio is open. Console colours are approximate. Turning off restores the previous state. Sync active.";
        }
        for(auto& row:content.rows){row.label=sx::i18n::tr(row.label);row.value=sx::i18n::tr(row.value);row.help=sx::i18n::tr(row.help);}
        sx::Settings settings(env);settings.set_content(&content);settings.enter();hui::InputFrame input;
        if(mode!="settings-categories") {
            // Search is the first root row; open the actual category rather
            // than rendering a root page that never exercises subtitle sizing.
            input.nav=hui::Direction::down;
            for(int i=0;i<(mode=="settings-lighting" ? 5 : 1);++i)settings.update(input,1.0f/60);
            input.nav=hui::Direction::none;
            input.pressed=hui::action_bit(hui::Action::confirm);settings.update(input,1.0f/60);input.pressed=0;
            if(mode!="settings-lighting" && settings.cursor_row()!=0) return 2;
        }
        for(int i=0;i<120;++i) settings.update(input,1.0f/60);
        hui::gfx::BackdropSpec backdrop;settings.draw(list,backdrop);
    }
    else if (mode == "live-timeshift-player" || mode == "player" || mode == "tracks" || mode == "chapters" || mode == "chapters-menu" || mode == "skip" || mode == "skip-focused" ||
        mode == "recap-focused" || mode == "credits-focused" || mode == "next-focused")
    {
        list.image(backdrop_texture,{0,0,1920,1080},hui::gfx::kFullUv,hui::gfx::Color::rgb(0xffffff));
        sx::PlayerUi player(env);
        player.state.title="The End of Oak Street";
        player.state.subtitle="Season 2  ·  Episode 5  ·  The Quiet Hours";
        player.state.audio="English · EAC3 5.1"; player.state.subs="English";
        player.state.position=2136; player.state.duration=7200; player.state.buffered=60;
        player.state.stats="HEVC 3840×2160 (hardware) · 24 fps · buffered 60 s · dropped 0";
        player.state.quality="Picture 3840×2160 10-bit HDR10 → SDR · Render 3840×2160 SDR 8-bit · 60 Hz · Audio stereo";
        player.state.line="Every story deserves its own voice.";
        player.state.controls=true;
        if(mode=="live-timeshift-player") {player.state.title="Live channel";player.state.subtitle="";player.state.live_buffer=true;player.state.live_start=120;player.state.live_edge=380;player.state.position=320;player.state.duration=0;player.state.buffered=2;player.state.paused=true;}
        if (mode == "skip" || mode == "skip-focused" || mode == "recap-focused" ||
            mode == "credits-focused" || mode == "next-focused") {
            player.state.controls=false;
            player.state.skip_label = mode == "recap-focused" ? "Skip Recap" :
                                      mode == "credits-focused" || mode == "next-focused" ? "Skip Credits" : "Skip Intro";
            player.state.episode_focused = mode != "skip";
            if (mode == "next-focused") {
                player.state.next_label = "Next: S2 E6  A Familiar Face";
                player.state.next_status = "Playing in 15 s";
                player.state.episode_action = 1;
            }
        }
        if(mode=="chapters" || mode=="chapters-menu") {
            player.state.chapters={{0,"A familiar place"},{1200,"The quiet hours"},{2400,"An unexpected visitor"},{4200,"A new beginning"},{6500,"Credits"}};
            player.state.chapter_active=1;
            player.state.chapter_labels={"0:00:00  A familiar place","0:20:00  The quiet hours","0:40:00  An unexpected visitor","1:10:00  A new beginning","1:48:20  Credits"};
        }
        if (mode == "tracks" || mode == "chapters-menu") {
            player.state.menu=true;
            player.state.audio_tracks={"English · EAC3 5.1", "Spanish · AC3 5.1", "Commentary · AAC stereo"};
            player.state.subtitle_tracks={"Off", "English", "Spanish", "French"};
            player.state.menu_row=0; player.state.subtitle_active=1;
            if(mode=="chapters-menu"){player.state.menu_column=2;player.state.menu_row=1;}
        }
        player.snap(); player.draw(list);
    }
    else if (mode == "home"||mode=="watched-home")
    {
        sx::BoardContent content;
        for (int r=0;r<2;++r) {
            sx::Row row; row.title=r ? "Popular TV" : sx::i18n::tr("Continue Watching");row.continue_watching=r==0;
            for (int i=0;i<9;++i) {
                sx::Title t; t.name="The Quiet Hours"; t.id=std::to_string(i); t.poster=poster_texture; t.backdrop=backdrop_texture;
                t.year="2026"; t.synopsis="A quiet town, a familiar face, and a story waiting to be told.";
                if(mode=="watched-home"){t.type="movie";t.watched=i%3==0;}
                if (!r) { t.progress=0.36f; t.badge="S2 E5"; }
                row.items.push_back(t);
            }
            content.rows.push_back(row);
        }
        sx::Board board(env); board.set_content(&content); board.enter();
        hui::InputFrame input;
        for (int i=0;i<120;++i) board.update(input,1.0f/60);
        hui::gfx::BackdropSpec backdrop; board.draw(list,backdrop);
    }
    else if (mode != "login")
    {
        sx::DetailContent content;
        content.title.name = "The End of Oak Street"; content.title.year = "2026";
        content.title.type="movie";content.title.watched=mode=="watched-movie"||mode=="watched-person";
        content.title.genres = "Drama  ·  Mystery";
        if (mode != "streams") {
            content.title.backdrop=backdrop_texture; content.title.poster=poster_texture;
            content.title.runtime="2h 08m"; content.title.imdb="8.2";
            content.directors="Avery Quinn"; content.cast="Alex Morgan, Sam Rivera, Taylor Reed";
        }
        content.title.synopsis = "Choose a source from your addons. Video, audio and language badges describe the release supplied by each addon.";
        content.stream_heading = sx::i18n::tr("Available streams"); content.stream_addons = {"AIOStreams","Pengu"};
        content.resume_label = sx::i18n::tr("Resume from ") + std::string("35:36");
        using B = sx::StreamBadge;
        for (int i = 0; i < 5; ++i)
        {
            sx::Stream s;
            s.addon = "AIOStreams"; s.name = "UHD⁴ᴷ  WEB-DL  [TB]";
            s.size = i == 0 ? "14 GB" : i == 1 ? "11 GB" : "10 GB";
            s.language = i == 0 ? "LA" : "MULTI"; s.seeds = "Direct / debrid";
            s.detail = "The.End.of.Oak.Street.2160p.WEB-DL.DV.HDR.HEVC.DDP5.1.mkv";
            s.badges = {B::web_dl,B::uhd,B::hdr,B::hevc,B::dolby_plus,B::channels_51};
            if (i == 0) s.badges.insert(s.badges.begin()+2,B::dolby_vision);
            content.streams.push_back(s);
        }
        if(mode=="source-ranking") {
            std::ifstream input(root+"/test-output/source-preferences/ui-scenes.json");nlohmann::json scenes;input>>scenes;
            const auto& scene=scenes.at("source-ranking");content.title.name="Example Show";content.title.year="2026";
            content.stream_heading="Season 1 · Episode 2";content.stream_addons={"Example addon"};content.streams.clear();
            content.streams_status=std::to_string(scene.at("hidden").get<int>())+" filtered. Source options > Show all sources.";
            for(const auto& row:scene.at("streams")) {
                sx::Stream s;s.name=row.at("name");s.size=row.at("size");s.language=row.at("language");s.addon="Example addon";
                s.badges=row.at("badges").get<std::vector<sx::StreamBadge>>();s.assessment=row.at("assessment");s.source_warning=row.at("warning");content.streams.push_back(s);
            }
        }
        if (mode == "series" || mode == "seasons") {
            content.series=true; content.seasons={"Season 1","Season 2","Season 3","Season 4","Specials"}; content.season=1;
            for (int i=0;i<12;++i) {
                sx::Episode e; e.number=i+1; e.title=i ? "A Familiar Face" : "The Quiet Hours";
                e.synopsis="A quiet town, a familiar face, and a story waiting to be told.";
                e.info="Oct 8, 2026"; e.thumb=backdrop_texture; e.watched=i==0; e.progress=i==1 ? 0.36f : -1;
                content.episodes.push_back(e);
            }
            content.episode_hint=1;
        }
        sx::Detail detail(env); detail.set_content(&content); detail.enter();
        if(mode=="watched-person")detail.toggle_cast();
        hui::InputFrame input;
        for (int i = 0; i < 120; ++i) detail.update(input,1.0f/60);
        if (mode == "seasons") { input.nav=hui::Direction::up; detail.update(input,1.0f/60); }
        hui::gfx::BackdropSpec backdrop; detail.draw(list,backdrop);
    }
    else sx::draw_sign_in(list, env, state, 1.0f, 1.0f);
    sx::sync_fonts(renderer, font_data, fonts);
    GLuint framebuffer, color;
    glGenFramebuffers(1, &framebuffer); glGenRenderbuffers(1, &color);
    glBindRenderbuffer(GL_RENDERBUFFER, color); glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, 1920, 1080);
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, color);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) return 8;
    glClearColor(0.f, 0.f, 0.f, 1.f);
    glClear(GL_COLOR_BUFFER_BIT);
    renderer.begin(); renderer.draw(list); renderer.present(framebuffer, 1920, 1080);
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    std::vector<unsigned char> pixels(1920 * 1080 * 4);
    glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    const auto error = glGetError();
    stbi_flip_vertically_on_write(1);
    const bool written = stbi_write_png(argv[2], 1920, 1080, 4, pixels.data(), 1920 * 4);
    std::fprintf(stderr, "%s: GL error 0x%x; %zu shapes\n", preview_name.c_str(), error, renderer.last_instances());
    return written && error == GL_NO_ERROR ? 0 : 9;
}
