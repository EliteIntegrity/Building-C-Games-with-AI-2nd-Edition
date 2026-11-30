// How ProblemApp shows the data's problems until Escape closes it, as
// ProblemApp.h says.
#include "ProblemApp.h"
#include <utility>   // std::move, for the fonts

namespace game
{

ProblemApp::ProblemApp(screen::draw::Fonts fonts, const std::string& heading,
                       const std::string& dataFolder,
                       const std::vector<std::string>& problems)
    : DeviceApp(std::move(fonts), PICTURES_DIR),
      list_(canvas(), heading,
            screen::debug::problemNote(dataFolder, device()), problems)
{
}

const char* ProblemApp::title() const
{
    return "Wickdown";
}

bool ProblemApp::handleShown(const SDL_Event& event)
{
    return list_.handle(event);
}

screen::Pressable* ProblemApp::shown()
{
    return &list_;
}

void ProblemApp::drawShown(screen::draw::Canvas& canvas)
{
    list_.draw(canvas);
}

}
