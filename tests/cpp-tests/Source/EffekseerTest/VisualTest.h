/****************************************************************************
 Copyright (c) 2019-present Simdsoft Limited.

 https://axmol.dev/

 SPDX-License-Identifier: MIT
 ****************************************************************************/

#ifndef _VISUALTEST_H_
#define _VISUALTEST_H_

#include "axmol/axmol.h"
#include "../BaseTest.h"
#include "EffekseerAxmol.h"

// A live viewer for the effects we care about: it loads any .efkefc from a directory (AX3_VISUAL_DIR,
// default the FFBE corpus), loops it, and keeps the camera still so two runs are comparable.
//
// Deliberately small. No asset table, no arm switches, no capture pipeline — drop a file in the directory
// and press N. The engine it runs is whatever tree this branch was built from, which is the point: the
// viewer validates the code under test instead of being another thing to keep in sync.
//
// Keys:  N / right arrow  next effect        P / left arrow  previous
//        SPACE            pause / resume     .               step one frame while paused
//        R                restart            O               ortho <-> perspective
//        - / =            zoom out / in
class VisualTest : public TestCase
{
public:
    CREATE_FUNC(VisualTest);

    VisualTest() = default;
    ~VisualTest() override;

    bool init() override;
    void update(float delta) override;
    void visit(const ax::SceneRenderState& state, const ax::Mat4& parentTransform, uint32_t parentFlags) override;

    std::string title() const override { return "AX3 Visual"; }

private:
    void scan();
    void load(int index);
    void applyCamera();
    void onKey(ax::KeyboardEvent::KeyCode code);
    void relabel(bool force = false);

    std::string _dir;
    std::vector<std::string> _files;
    int _index = 0;

    efk::EffectManager* _manager = nullptr;
    efk::EffectEmitter* _emitter = nullptr;
    ax::Label* _label            = nullptr;
    ax::Camera* _camera          = nullptr;

    bool _paused      = false;
    bool _ortho       = true;
    float _zoom       = 1.0f;
    long _frame       = 0;
    double _mtime     = 0.0;
    float _reloadTick = 0.0f;
    std::string _status;
    std::string _rendered;  // last text pushed to the label; avoids a relayout every frame
};

// The registry holds TestBase objects, and a TestCase is a Scene, so the viewer needs this one-line
// suite to be reachable from the menu.
class VisualTests : public TestSuite
{
public:
    VisualTests();
};

#endif  // _VISUALTEST_H_