#include "parser.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/LevelBrowserLayer.hpp>
#include <asp/fs/fs.hpp>

using namespace geode::prelude;

// stupid iOS crashes when you open the folder picker
static const file::FilePickOptions& getImportPickOptions()
{
    static const auto OPTIONS = file::FilePickOptions{
        .defaultPath = std::nullopt,
#ifndef GEODE_IS_IOS
        .filters = {{.description = "Impossible Game Levels (.lvl)", .files = {"*.lvl"}}}
#else
        .filters = {{.description = "Impossible Game Levels (.dat)", .files = {"*.dat"}}}
#endif
    };
    return OPTIONS;
}

static Result<std::pair<asp::fs::Path, std::string>> handleLevelFile(asp::fs::Path path)
{
    asp::fs::Path levelFilePath = path;

    if (path.isDir())
    {
        GEODE_UNWRAP_INTO(
            auto entries,
            asp::fs::iterDir(path).mapErr(
                [](const asp::fs::Error& err)
                {
                    return fmt::format("Failed to read directory: {}", err);
                }
            )
        );

        bool found = false;
        for (auto&& entryResult : entries)
        {
            GEODE_UNWRAP_INTO(
                auto entry,
                std::move(entryResult)
                    .mapErr(
                        [](const asp::fs::Error& err)
                        {
                            return fmt::format("Failed to read directory entry: {}", err);
                        }
                    )
            );

            if (entry.isDir())
            {
                continue;
            }

            auto ext = entry.path.extension();
            if (ext && utils::string::toLower(std::string(*ext)) == "dat")
            {
                levelFilePath = std::move(entry.path);
                found = true;
                break;
            }
        }

        if (!found)
        {
            return Err("No .dat file found inside selected .lvl folder.");
        }
    }

    GEODE_UNWRAP_INTO(
        auto igLevel,
        Level::create(levelFilePath)
            .mapErr(
                [](const std::string& err)
                {
                    return err.empty() ? "This is not a valid Impossible Game level!" : err;
                }
            )
    );

    if (igLevel.getBlockCount() == 0 && igLevel.getBackgroundCount() == 0 && igLevel.getEndPos() == 3015)
    {
        return Err("This is most likely not a valid Impossible Game level file");
    }

    GEODE_UNWRAP_INTO(auto innerLevelString, Level::buildObjectString(igLevel));

    return Ok(std::make_pair(std::move(path), ZipUtils::compressString(innerLevelString, false, 0, 0)));
}

class $modify(ImportLayer, LevelBrowserLayer)
{
    struct Fields
    {
        async::TaskHolder<Result<std::pair<asp::fs::Path, std::string>>> m_importTask;
    };

    void onImport()
    {
        auto fields = m_fields.self();

        if (fields->m_importTask.isPending())
        {
            return;
        }

#ifdef GEODE_IS_IOS
        auto mode = file::PickMode::OpenFile;
#else
        auto mode = file::PickMode::OpenFolder;
#endif

        fields->m_importTask.spawn(
            "Importing Impossible Game Level",
            [mode]() -> arc::Future<Result<std::pair<asp::fs::Path, std::string>>>
            {
                auto pickResult = co_await file::pick(mode, getImportPickOptions());
                if (pickResult.isErr() || !pickResult.unwrap().has_value())
                {
                    co_return Err("");
                }

                co_return handleLevelFile(std::move(*pickResult.unwrap()));
            }(),

            [this](Result<std::pair<asp::fs::Path, std::string>> result) -> void
            {
                if (result.isErr())
                {
                    auto err = result.unwrapErr();
                    if (!err.empty())
                    {
                        FLAlertLayer::create("Import Error", err, "OK")->show();
                    }
                    return;
                }

                auto [path, levelString] = std::move(result).unwrap();

                std::string name;
                for (auto part : path.components())
                {
                    if (part.size() >= 4 && utils::string::toLower(std::string(part)).ends_with(".lvl"))
                    {
                        name = std::string(asp::fs::PathView(part).stem().value_or(part));
                        break;
                    }
                }

                if (name.empty())
                {
                    auto ext = path.extension();
                    if (ext && utils::string::toLower(std::string(*ext)) == "lvl")
                    {
                        name = std::string(path.stem().value_or(""));
                    }
                }

                if (!name.empty())
                {
                    std::string first = name.substr(0, 1);
                    utils::string::toUpperIP(first);
                    name = first + name.substr(1);
                }
                else
                {
                    name = "Impossible Game Import";
                }

                auto* gdLevel = GJGameLevel::create();
                gdLevel->m_levelType = GJLevelType::Editor;
                gdLevel->m_levelString = std::move(levelString);
                gdLevel->m_levelName = std::move(name);

                LocalLevelManager::get()->m_localLevels->insertObject(gdLevel, 0);

                auto* scene = CCScene::create();
                scene->addChild(LevelBrowserLayer::create(GJSearchObject::create(SearchType::MyLevels)));
                CCDirector::sharedDirector()->replaceScene(CCTransitionFade::create(.5f, scene));
            }
        );
    }

    bool init(GJSearchObject* search)
    {
        if (!LevelBrowserLayer::init(search))
        {
            return false;
        }

        if (search->m_searchType == SearchType::MyLevels || search->m_searchType == SearchType::MyLists)
        {
            auto* btnMenu = this->getChildByID("new-level-menu");
            auto* sprite = CircleButtonSprite::createWithSpriteFrameName(
                "file.png"_spr,
                .85f,
                CircleBaseColor::Pink,
                CircleBaseSize::Big
            );
            auto* igImportBtn = Button::createWithNode(
                sprite,
                [this](auto)
                {
                    onImport();
                }
            );

            igImportBtn->setID("import-ig-level-button"_spr);

            btnMenu->addChild(igImportBtn);
            btnMenu->updateLayout();
        }
        return true;
    }
};
