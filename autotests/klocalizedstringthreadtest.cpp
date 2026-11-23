/*
    SPDX-FileCopyrightText: 2026 Ian Monroe <imonroe@kde.org>
    SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
*/

#include <KLocalizedString>

#include <QCoreApplication>
#include <QMutex>
#include <QMutexLocker>
#include <QStringList>
#include <QTest>
#include <QThread>

#include <tuple>

namespace
{
QMutex s_warningsMutex;
QStringList s_warnings;

void failOnWarningHandler(QtMsgType type, const QMessageLogContext & /*context*/, const QString &msg)
{
    if (type == QtWarningMsg || type == QtCriticalMsg || type == QtFatalMsg) {
        QMutexLocker lock(&s_warningsMutex);
        s_warnings.append(msg);
    }
}
}

class KLocalizedStringThreadTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void testFirstUseFromWorkerThread()
    {
        qInstallMessageHandler(failOnWarningHandler);

        // first KLocalizedString call in this process is in a worker thread
        std::unique_ptr<QThread> worker(QThread::create([] {
            std::ignore = ki18nd("ki18n6", "test").toString();
        }));
        worker->start();
        QVERIFY(worker->wait());

        // Let the queued LanguageChangeEventHandler setup run on the main thread.
        QCoreApplication::processEvents();

        QMutexLocker lock(&s_warningsMutex);
        QVERIFY2(s_warnings.isEmpty(), qPrintable(s_warnings.join(u'\n')));
    }
};

QTEST_GUILESS_MAIN(KLocalizedStringThreadTest)

#include "klocalizedstringthreadtest.moc"
