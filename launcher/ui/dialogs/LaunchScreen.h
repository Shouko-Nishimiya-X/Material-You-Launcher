// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QDialog>
#include <QElapsedTimer>
#include <QList>
#include <QMetaObject>
#include <QPointer>
#include <QTimer>

class LaunchTask;
class QLabel;
class QPushButton;
class Task;
class WavyProgressBar;

/**
 * Splash shown from the moment an instance is launched until the Minecraft window is actually open.
 * The object names of the bar and the status label match ProgressDialog, so the home screen mirrors them.
 */
class LaunchScreen : public QDialog {
    Q_OBJECT
   public:
    LaunchScreen(const QString& instanceName, LaunchTask* launcher, QWidget* parent = nullptr);

   signals:
    void gameOpened();
    void cancelRequested();

   protected:
    void reject() override;

   private:
    void watch(Task* step);
    void setPhase(int phase, const QString& title);
    void waitForGame();
    void checkGame();
    void finish(bool opened);

    QPointer<LaunchTask> m_launcher;
    QPointer<Task> m_step;
    QList<QMetaObject::Connection> m_stepConnections;
    QLabel* m_status;
    QLabel* m_details;
    QLabel* m_phases[4];
    WavyProgressBar* m_bar;
    QPushButton* m_cancel;
    QTimer m_poll;
    QElapsedTimer m_waiting;
    int m_phase = 0;
    bool m_done = false;
};
