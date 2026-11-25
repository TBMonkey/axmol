/****************************************************************************
 Copyright (c) 2019-present Simdsoft Limited.

 https://axmol.dev/

 SPDX-License-Identifier: MIT
 ****************************************************************************/

#include "VisualTest.h"

#include <algorithm>
#include <cstdlib>
#include <ctime>

#include <sys/stat.h>

using namespace ax;

namespace
{
constexpr float kStepSeconds = 1.0f / 60.0f;
constexpr const char* kDefaultDir = "/home/thetb/projects/FFBE_Corpus_2x/converted/battle_effect";

double fileMTime(const std::string& path)
{
    struct stat st {};
    if (::stat(path.c_str(), &st) != 0)
        return 0.0;
    return static_cast<double>(st.st_mtime) + st.st_mtim.tv_nsec * 1e-9;
}

bool isEffectFile(const std::string& name)
{
    static constexpr const char* kExt = ".efkefc";
    constexpr size_t n               = 7;
    return name.size() > n && name.compare(name.size() - n, n, kExt) == 0;
}
}  // namespace

VisualTests::VisualTests()
{
    addTestCase("AX3 Visual", []() { return new VisualTest(); });
}

VisualTest::~VisualTest()
{
    if (_emitter)
    {
        _emitter->stop();
        _emitter->removeFromParent();
        _emitter->release();
        _emitter = nullptr;
    }
    if (_manager)
    {
        _manager->release();
        _manager = nullptr;
    }
}

bool VisualTest::init()
{
    if (!TestCase::init())
        return false;

    const char* env = ::getenv("AX3_VISUAL_DIR");
    _dir            = (env && *env) ? env : kDefaultDir;

    // Effects reference their textures by relative path; the corpus keeps them beside the effect's parent.
    FileUtils::getInstance()->addSearchPath(_dir, true);
    FileUtils::getInstance()->addSearchPath(_dir + "/..", true);

    scan();

    _manager = efk::EffectManager::create(_director->getVisibleSize());
    _manager->setIsDistortionEnabled(true);

    _camera = Camera::create(CameraMode::Ortho);
    _camera->setCameraFlag(CameraFlag::USER1);
    _camera->setBackgroundBrush(CameraBackgroundBrush::createColorBrush(Color(Color32(0, 0, 0)), 1.0f));
    addChild(_camera);
    applyCamera();

    _label = Label::createWithTTF("", "fonts/Marker Felt.ttf", 16);
    _label->setAnchorPoint(Vec2(0.0f, 1.0f));
    _label->setPosition(Vec2(8.0f, _director->getVisibleSize().height - 8.0f));
    addChild(_label, 100);

    auto kb          = KeyboardEventListener::create();
    kb->onKeyPressed = [this](KeyboardEvent* event) { onKey(event->getKeyCode()); };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(kb, this);

    scheduleUpdate();
    load(0);
    return true;
}

void VisualTest::scan()
{
    _files = FileUtils::getInstance()->listFiles(_dir);
    _files.erase(std::remove_if(_files.begin(), _files.end(), [](const std::string& f) { return !isEffectFile(f); }),
                 _files.end());
    std::sort(_files.begin(), _files.end());
}

void VisualTest::load(int index)
{
    if (_emitter)
    {
        _emitter->stop();
        _emitter->removeFromParent();
        _emitter->release();
        _emitter = nullptr;
    }

    if (_files.empty())
    {
        _status = fmt::format("no .efkefc in {}", _dir);
        relabel(true);
        return;
    }

    const int count = static_cast<int>(_files.size());

    _index = ((index % count) + count) % count;

    const std::string path = _dir + "/" + _files[_index];
    auto effect            = efk::Effect::create(path, 1.0f);
    if (!effect)
    {
        _status = fmt::format("[{}/{}] {}  -- LOAD FAILED", _index + 1, count, _files[_index]);
        relabel(true);
        return;
    }

    _emitter = efk::EffectEmitter::create(_manager);
    _emitter->setEffect(effect);
    _emitter->setPlayOnEnter(true);
    _emitter->setCameraMask(static_cast<int>(CameraFlag::USER1));
    _emitter->setIsLooping(true);
    _emitter->retain();
    addChild(_emitter, 0);

    _frame       = 0;
    _mtime       = fileMTime(path);
    _reloadTick  = 0.0f;
    _status.clear();
    relabel(true);
}

void VisualTest::applyCamera()
{
    const auto visible = _director->getVisibleSize();
    if (_ortho)
    {
        // The client is orthographic in window pixels; the effect manager projects with the same size.
        _camera->configureOrthographicView(Vec2(visible.width * _zoom, visible.height * _zoom), -1000.0f, 1000.0f);
        _camera->setPosition3D(Vec3(visible.width * 0.5f, visible.height * 0.5f, 1000.0f));
        _camera->lookAt(Vec3(visible.width * 0.5f, visible.height * 0.5f, 0.0f));
    }
    else
    {
        _camera->configurePerspective(60.0f, visible.width / visible.height, 1.0f, 10000.0f);
        _camera->setPosition3D(Vec3(visible.width * 0.5f, visible.height * 0.5f, 1600.0f * _zoom));
        _camera->lookAt(Vec3(visible.width * 0.5f, visible.height * 0.5f, 0.0f));
    }
}

void VisualTest::onKey(KeyboardEvent::KeyCode code)
{
    switch (code)
    {
    case KeyboardEvent::KeyCode::KEY_N:
    case KeyboardEvent::KeyCode::KEY_RIGHT_ARROW:
        load(_index + 1);
        break;
    case KeyboardEvent::KeyCode::KEY_P:
    case KeyboardEvent::KeyCode::KEY_LEFT_ARROW:
        load(_index - 1);
        break;
    case KeyboardEvent::KeyCode::KEY_SPACE:
        _paused = !_paused;
        break;
    case KeyboardEvent::KeyCode::KEY_PERIOD:
        if (_paused && _manager)
        {
            _manager->update(kStepSeconds);
            ++_frame;
        }
        break;
    case KeyboardEvent::KeyCode::KEY_R:
        load(_index);
        break;
    case KeyboardEvent::KeyCode::KEY_O:
        _ortho = !_ortho;
        applyCamera();
        break;
    case KeyboardEvent::KeyCode::KEY_MINUS:
        _zoom *= 1.25f;
        applyCamera();
        break;
    case KeyboardEvent::KeyCode::KEY_EQUAL:
        _zoom /= 1.25f;
        applyCamera();
        break;
    default:
        break;
    }
    relabel(true);
}

void VisualTest::relabel(bool force)
{
    if (!_label)
        return;

    std::string text;
    if (_files.empty())
        text = _status;
    else
        text = fmt::format("[{}/{}] {}  frame {}  {}{}  ({}x)", _index + 1, _files.size(), _files[_index], _frame,
                           _paused ? "PAUSED" : "playing", _status.empty() ? "" : "  " + _status,
                           _ortho ? "ortho" : "persp");

    if (force || text != _rendered)
    {
        _label->setString(text);
        _rendered = std::move(text);
    }
}

void VisualTest::update(float delta)
{
    if (_manager && !_paused)
    {
        _manager->update(delta);
        ++_frame;
    }

    // The interesting loop when a node is being isolated: edit the .efkefc, it reloads on its own.
    _reloadTick += delta;
    if (_reloadTick >= 0.25f)
    {
        _reloadTick = 0.0f;
        if (!_files.empty())
        {
            const double m = fileMTime(_dir + "/" + _files[_index]);
            if (m != 0.0 && _mtime != 0.0 && m != _mtime)
                load(_index);
        }
    }

    relabel();
}

void VisualTest::visit(const SceneRenderState& state, const Mat4& parentTransform, uint32_t parentFlags)
{
    if (_manager)
        _manager->begin(state, _globalZOrder);
    Scene::visit(state, parentTransform, parentFlags);
    if (_manager)
        _manager->end(state, _globalZOrder);
}