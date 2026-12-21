// Copyright (C) 2026 Jarek Kobus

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
    Q_OBJECT
public:
    BlockItem(QGraphicsItem *parent = nullptr) : QGraphicsObject(parent) {}
    QRectF boundingRect() const override { return {0, 0, 50, 50}; }
    void paint(QPainter *p, const QStyleOptionGraphicsItem *, QWidget *) override {
        p->fillRect(boundingRect(), Qt::blue);
    }
};

struct BlockSpec
{
    BlockItem *block;
    std::chrono::milliseconds delay;
};

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QGraphicsScene scene(0, 0, 300, 300);
    scene.setBackgroundBrush(Qt::black);

    std::array<BlockItem *, 4> blocks;
    for (int i = 0; i < 4; ++i) {
        blocks[i] = new BlockItem;
        blocks[i]->setZValue(i);
        scene.addItem(blocks[i]);
    }

    const QList<std::array<QPointF, 4>> states = {
        {QPointF{100, 0},   {150, 0},   {200, 0},   {250, 0}},
        {QPointF{250, 100}, {250, 150}, {250, 200}, {250, 250}},
        {QPointF{150, 250}, {100, 250}, {50, 250},  {0, 250}},
        {QPointF{0, 150},   {0, 100},   {0, 50},    {0, 0}},
        {QPointF{100, 100}, {150, 100}, {100, 150}, {150, 150}},
        {QPointF{50, 50},   {200, 50},  {50, 200},  {200, 200}},
        {QPointF{0, 0},     {250, 0},   {0, 250},   {250, 250}}
    };

    for (int i = 0; i < 4; ++i)
        blocks[i]->setPos(states[0][i]);

    Storage<int> lastState;

    const ListIterator iterator(QList<BlockSpec>{
        {blocks[0], 200ms},
        {blocks[1], 150ms},
        {blocks[2], 100ms},
        {blocks[3], 0ms}
    });

    const auto selectRandomState = [lastState, count = states.size()] {
        int next = *lastState;
        while (next == *lastState)
            next = QRandomGenerator::global()->bounded(count);
        *lastState = next;
    };

    const auto onTimeoutSetup = [iterator](std::chrono::milliseconds &timeout) {
        timeout = iterator->delay;
    };

    const auto onAnimationSetup = [iterator, lastState, states](QPropertyAnimation &anim) {
        anim.setTargetObject(iterator->block);
        anim.setPropertyName("pos");
        anim.setEndValue(states[*lastState][iterator.iteration()]);
        anim.setDuration(1000);
        anim.setEasingCurve(QEasingCurve::OutElastic);
    };

    const Group choreography {
        lastState,
        Forever {
            timeoutTask(1250ms, DoneResult::Success),
            QSyncTask(selectRandomState),
            For (iterator) >> Do {
                parallel,
                Group {
                    QTimeoutTask(onTimeoutSetup, DoneResult::Success),
                    PropertyAnimationTask(onAnimationSetup)
                }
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

#include "main.moc"
