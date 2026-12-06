#include <ui/ImageTextures.hpp>
#include <ui/Qt5Import.hpp>

int main(int argc, char** argv)
{
    if (argc != 2) return 1;
    const auto form = ui::loadQt5Form(argv[1]);
    auto images = ui::ImageTextures::create(form);
    return images->size() == 1 ? 0 : 2;
}
