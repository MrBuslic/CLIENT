#ifndef QPROGRESSINDICATOR_H
#define QPROGRESSINDICATOR_H

#include <QWidget>
#include <QColor>

/**
 *!\class QProgressIndicator
 *	\brief Индикатор отображения загрузки программы
 *	
 */
class QProgressIndicator : public QWidget
{
    Q_OBJECT
	///Своства индикатора
	///Задержка
    Q_PROPERTY(int delay READ animationDelay WRITE setAnimationDelay)
	///Флаг отображения при отключенной анимации
    Q_PROPERTY(bool displayedWhenStopped READ isDisplayedWhenStopped WRITE setDisplayedWhenStopped)
	///Цвет индикатора
    Q_PROPERTY(QColor color READ color WRITE setColor)
public:
	/**
	 *	\brief Конструктор класса QProgressIndicator
	 *	\param parent - родительский графический элемент
	 */
    QProgressIndicator(QWidget* parent = 0);
	/**
	 *	\brief Возвращает задержку шага анимации
	 *	\return Количество миллисекунд между шагами анимации. По умолчанию 40 мс.
	 */
    int animationDelay() const { return m_delay; }
	/**
	 *	\brief Возвращает текущее состояние анимации
	 *	\return Состояние анимации
	 */
    bool isAnimated () const;
	/**
	 *	\brief Возвращает Флаг отображения при отключенной анимации
	 *	\return Состояние анимации. По умолчанию выключен.
	 */
    bool isDisplayedWhenStopped() const;
	/**
	 *	\brief Возвращает цвет индикатора
	 *	\return Цвет индикатора
	 */
    const QColor & color() const { return m_color; }
	/**
	 *	\brief Возвращает размер
	 *	\return Размер
	 */
    virtual QSize sizeHint() const;
	/**
	 *	\brief Задает длинну относительно заданной ширины
	 *	\param w - ширина
	 *	\return Новую длинну
	 */
    int heightForWidth(int w) const;
public slots:
	/**
	 *	\brief Начало анимации 
	 */
    void startAnimation();
	/**
	 *	\brief Прекращение анимации 
	 */
    void stopAnimation();
	/**
	 *	\brief Задает шаг задержки анимации
	 *	\param delay - задержка в миллисекундах.
	 */
    void setAnimationDelay(int delay);
	/**
	 *	\brief Задает флаг отображения при отключенной анимации
	 *	\param state - состояние флага отображения.
	 */
    void setDisplayedWhenStopped(bool state);
	/**
	 *	\brief Задает цвет индикатора
	 *	\param color - цвет
	 */
    void setColor(const QColor & color);
protected:
	/**
	 *	\brief Обработчик событий таймера
	 *	Осуществляется поворот угла и обновление индикатора
	 *	\param ev - событие таймера
	 */
    virtual void timerEvent(QTimerEvent * ev); 
	/**
	 *	\brief Обработчик событий отрисовщика
	 *	\param ev - событие отрисовщика
	 */
    virtual void paintEvent(QPaintEvent * ev);
private:
	void paintImage(QPainter* p, QColor color, int capsule_num);
	///Цветовой список
	QVector<QColor> cycle_colors;
	///Индекс элемента цикла
	int paint_count_index;
	///Текущий индекс цвета из списка
	unsigned int cur_color_index;
	///Угол поворота кисти отрисовщика
    int m_angle;
	///Таймер
    int m_timerId;
	///Задержка анимации
    int m_delay;
	///Флаг отображения при отключенной анимации
    bool m_displayedWhenStopped;
	///Текущий цвет индикатора
    QColor m_color;
	///Прошлый цвет индикатора
	QColor old_color;
};

#endif // QPROGRESSINDICATOR_H
