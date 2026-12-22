/* Copyright 2013-2021 MultiMC Contributors
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "PageDialog.h"

#include <QDialogButtonBox>
#include <QKeyEvent>
#include <QPushButton>
#include <QVBoxLayout>
#include <QGuiApplication>
#include <QScreen>

#include "Application.h"
#include "settings/SettingsObject.h"

#include "ui/widgets/PageContainer.h"

PageDialog::PageDialog(BasePageProvider* pageProvider, QString defaultId, QWidget* parent) : QDialog(parent)
{
    setWindowTitle(pageProvider->dialogTitle());
    m_container = new PageContainer(pageProvider, std::move(defaultId), this);

    auto* mainLayout = new QVBoxLayout(this);

    auto* focusStealer = new QPushButton(this);
    mainLayout->addWidget(focusStealer);
    focusStealer->setDefault(true);
    focusStealer->hide();

    mainLayout->addWidget(m_container);
    mainLayout->setSpacing(0);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    setLayout(mainLayout);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Help | QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Ok)->setText(tr("&OK"));
    buttons->button(QDialogButtonBox::Cancel)->setText(tr("&Cancel"));
    buttons->button(QDialogButtonBox::Help)->setText(tr("Help"));
    buttons->setContentsMargins(0, 0, 6, 6);
    m_container->addButtons(buttons);

    connect(buttons->button(QDialogButtonBox::Ok), &QPushButton::clicked, this, &PageDialog::accept);
    connect(buttons->button(QDialogButtonBox::Cancel), &QPushButton::clicked, this, &PageDialog::reject);
    connect(buttons->button(QDialogButtonBox::Help), &QPushButton::clicked, m_container, &PageContainer::help);

    // Settings pages need enough room for their sidebars and bottom actions.
    // Derive safe dimensions from the screen so smaller displays remain usable.
    QScreen* targetScreen = parent && parent->screen() ? parent->screen() : QGuiApplication::primaryScreen();
    const QRect available = targetScreen ? targetScreen->availableGeometry() : QRect(0, 0, 1280, 800);
    const int minimumWidth = qMax(560, qMin(920, available.width() - 48));
    const int minimumHeight = qMax(480, qMin(620, available.height() - 48));
    setMinimumSize(minimumWidth, minimumHeight);

    const QSize initialSize(qMax(minimumWidth, qMin(1080, available.width() - 120)),
                            qMax(minimumHeight, qMin(680, available.height() - 80)));
    resize(initialSize);

    const QByteArray savedGeometry = QByteArray::fromBase64(APPLICATION->settings()->get("PagedGeometry").toString().toUtf8());
    if (savedGeometry.isEmpty() || !restoreGeometry(savedGeometry)) {
        const QPoint center = parent ? parent->frameGeometry().center() : available.center();
        move(center - QPoint(width() / 2, height() / 2));
    }

    // Save geometry for both OK and Cancel, not only the accepted path.
    connect(this, &QDialog::finished, this, [this] {
        APPLICATION->settings()->set("PagedGeometry", QString::fromUtf8(saveGeometry().toBase64()));
    });
}

void PageDialog::accept()
{
    if (handleClose())
        QDialog::accept();
}

void PageDialog::closeEvent(QCloseEvent* event)
{
    if (handleClose())
        QDialog::closeEvent(event);
}

bool PageDialog::handleClose()
{
    qDebug() << "Paged dialog close requested";
    if (!m_container->prepareToClose())
        return false;

    qDebug() << "Paged dialog close approved";
    qDebug() << "Paged dialog geometry will be saved on finish";

    emit applied();
    return true;
}
