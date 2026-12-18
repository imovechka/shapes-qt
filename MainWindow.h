#pragma once
#include "ShapeItem.h"
#include <QComboBox>
#include <QLineEdit>
#include <QMainWindow>
#include <QMap>
#include <QSpinBox>
#include <QSqlTableModel>
#include <QTableView>

class MainWindow : public QMainWindow {
public:
    MainWindow();
    void addShape();       // по значениям из элементов управления
    void linkSelected();   // связать две выделенные фигуры
    void deleteSelected();

    QGraphicsScene* scene;
    QComboBox* typeBox;

protected:
    void closeEvent(QCloseEvent* event) override;

private:
    void loadScene();
    void connectShapes(ShapeItem* a, ShapeItem* b);
    void syncDatabase();   // записать связи, количество и координаты
    void applyFilter();

    QMap<int, ShapeItem*> shapes_;
    QSpinBox* widthBox_;
    QSpinBox* heightBox_;
    QSpinBox* sidesBox_;
    QLineEdit* idFilter_;
    QComboBox* typeFilter_;
    QSpinBox* minCount_;
    QSpinBox* maxCount_;
    QSqlTableModel* model_;
    QTableView* table_;
};
