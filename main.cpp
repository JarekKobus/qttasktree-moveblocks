// Copyright (C) 2027 Jarek Kobus

#include <QApplication>
#include <QGraphicsObject>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QPainter>
#include <QPropertyAnimation>
#include <QRandomGenerator>
#include <QTaskTree>
#include <array>

using namespace QtTaskTree;
using namespace std::chrono_literals;

struct PropertyAnimationTaskAdapter
{
    void operator()(QPropertyAnimation *anim, QTaskInterface *iface) const
    {
        QObject::connect(anim, &QAbstractAnimation::finished, iface, [iface] {
            iface->reportDone(DoneResult::Success);
        });
        anim->start();
    }
};

using PropertyAnimationTask = QCustomTask<QPropertyAnimation, PropertyAnimationTaskAdapter>;

class BlockItem : public QGraphicsObject
{
public:
    BlockItem(QGraphicsItem *parent = nullptr) : QGraphicsObject(parent) {}
    QRectF boundingRect() const override { return {0, 0, 50, 50}; }
    void paint(QPainter *p, const QStyleOptionGraphicsItem *, QWidget *) override {
        p->fillRect(boundingRect(), QColor(0x3B, 0x9A, 0xE1));
    }
};

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QGraphicsScene scene(0, 0, 300, 300);
    scene.setBackgroundBrush(Qt::black);

    const QList<std::array<QPointF, 4>> states = {
        {QPointF{100, 0},   {150, 0},   {200, 0},   {250, 0}},
        {QPointF{250, 100}, {250, 150}, {250, 200}, {250, 250}},
        {QPointF{150, 250}, {100, 250}, {50, 250},  {0, 250}},
        {QPointF{0, 150},   {0, 100},   {0, 50},    {0, 0}},
        {QPointF{100, 100}, {150, 100}, {100, 150}, {150, 150}},
        {QPointF{50, 50},   {200, 50},  {50, 200},  {200, 200}},
        {QPointF{0, 0},     {250, 0},   {0, 250},   {250, 250}}
    };

    std::array<BlockItem *, 4> blocks;
    for (int i = 0; i < 4; ++i) {
        blocks[i] = new BlockItem;
        blocks[i]->setZValue(i);
        blocks[i]->setPos(states[0][i]);
        scene.addItem(blocks[i]);
    }

    Storage<int> lastState;

    const auto selectRandomState = [lastState, count = states.size()] {
        int next = *lastState;
        while (next == *lastState)
            next = QRandomGenerator::global()->bounded(count);
        *lastState = next;
    };

    const auto animateBlockTask = [&blocks, lastState, &states](int index, std::chrono::milliseconds delay) {
        const auto onAnimationSetup = [block = blocks[index], index, lastState, &states](QPropertyAnimation &anim) {
            anim.setTargetObject(block);
            anim.setPropertyName("pos");
            anim.setEndValue(states[*lastState][index]);
            anim.setDuration(1000);
            anim.setEasingCurve(QEasingCurve::OutElastic);
        };
        return Group {
            timeoutTask(delay, DoneResult::Success),
            PropertyAnimationTask(onAnimationSetup)
        };
    };

    const Group choreography {
        lastState,
        Forever {
            timeoutTask(1250ms, DoneResult::Success),
            QSyncTask(selectRandomState),
            Group {
                parallel,
                animateBlockTask(0, 200ms),
                animateBlockTask(1, 150ms),
                animateBlockTask(2, 100ms),
                animateBlockTask(3, 0ms)
            }
        }
    };

    QGraphicsView view(&scene);
    view.setFrameStyle(0);
    view.resize(300, 300);
    view.show();

    QTaskTree tree(choreography);
    tree.start();

    return app.exec();
}
