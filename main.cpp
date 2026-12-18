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

struct AnimationAdapter
{
    void operator()(QPropertyAnimation *anim, QTaskInterface *iface) const
    {
        QObject::connect(anim, &QAbstractAnimation::finished, iface, [iface] {
            iface->reportDone(DoneResult::Success);
        });
        anim->start();
    }
};

using QPropertyAnimationTask = QCustomTask<QPropertyAnimation, AnimationAdapter>;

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

static ExecutableItem moveWithDelay(QObject *target, const Storage<int> &lastState,
                                    const QList<std::array<QPointF, 4>> &states,
                                    int blockIdx, std::chrono::milliseconds delay)
{
    return Group {
        timeoutTask(delay, DoneResult::Success),
        QPropertyAnimationTask([target, lastState, states, blockIdx](QPropertyAnimation &anim) {
            anim.setTargetObject(target);
            anim.setPropertyName("pos");
            anim.setEndValue(states[*lastState][blockIdx]);
            anim.setDuration(1000);
            anim.setEasingCurve(QEasingCurve::OutElastic);
        })
    };
}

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

    const Group choreography {
        lastState,
        Forever {
            timeoutTask(1250ms, DoneResult::Success),
            QSyncTask([lastState, count = states.size()] {
                int next = *lastState;
                while (next == *lastState)
                    next = QRandomGenerator::global()->bounded(count);
                *lastState = next;
            }),
            Group {
                parallel,
                moveWithDelay(blocks[0], lastState, states, 0, 200ms),
                moveWithDelay(blocks[1], lastState, states, 1, 150ms),
                moveWithDelay(blocks[2], lastState, states, 2, 100ms),
                moveWithDelay(blocks[3], lastState, states, 3, 0ms)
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
