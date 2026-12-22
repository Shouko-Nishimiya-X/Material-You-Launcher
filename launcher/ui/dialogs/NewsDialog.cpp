#include "NewsDialog.h"

#include "Application.h"
#include "settings/SettingsObject.h"

#include "ui_NewsDialog.h"

NewsDialog::NewsDialog(QList<NewsEntryPtr> entries, QWidget* parent) : QDialog(parent), ui(new Ui::NewsDialog())
{
    ui->setupUi(this);

    // News articles can contain remote images. Use a registered metadata-cache
    // namespace before the QTextBrowser starts requesting those images.
    ui->currentArticleContentBrowser->setMetaEntry("meta");

    for (const auto& entry : entries) {
        if (!entry)
            continue;

        auto* item = new QListWidgetItem(entry->title, ui->articleListWidget);
        m_entries.insert(item->text(), entry);
    }

    connect(ui->toggleListButton, &QPushButton::clicked, this, &NewsDialog::toggleArticleList);

    m_article_list_hidden = ui->articleListWidget->isHidden();

    if (auto* first_item = ui->articleListWidget->item(0)) {
        ui->articleListWidget->setCurrentItem(first_item);
        selectedArticleChanged(first_item->text());
    } else {
        // A failed or empty RSS feed must never dereference a missing first item.
        ui->articleTitleLabel->setText(tr("No news available."));
        ui->currentArticleContentBrowser->setText(tr("There are currently no news articles to display."));
        ui->toggleListButton->setEnabled(false);
    }

    // Connect after the initial article has been displayed to avoid loading it twice.
    connect(ui->articleListWidget, &QListWidget::currentTextChanged, this, &NewsDialog::selectedArticleChanged);

    connect(this, &QDialog::finished, this,
            [this] { APPLICATION->settings()->set("NewsGeometry", QString::fromUtf8(saveGeometry().toBase64())); });
    const QByteArray base64Geometry = APPLICATION->settings()->get("NewsGeometry").toString().toUtf8();
    restoreGeometry(QByteArray::fromBase64(base64Geometry));
}

NewsDialog::~NewsDialog()
{
    // Ignore image downloads that may still be pending when the dialog closes.
    if (ui && ui->currentArticleContentBrowser)
        ui->currentArticleContentBrowser->flush();
    delete ui;
}

void NewsDialog::selectedArticleChanged(const QString& new_title)
{
    const auto article_it = m_entries.constFind(new_title);
    if (article_it == m_entries.cend() || !article_it.value())
        return;

    const auto& article_entry = article_it.value();

    // Prevent a previous article's delayed image requests from modifying the
    // document after the user has selected a different article.
    ui->currentArticleContentBrowser->flush();
    ui->articleTitleLabel->setText(QString("<a href='%1'>%2</a>").arg(article_entry->link, new_title));
    ui->currentArticleContentBrowser->setText(article_entry->content);
}

void NewsDialog::toggleArticleList()
{
    m_article_list_hidden = !m_article_list_hidden;

    ui->articleListWidget->setHidden(m_article_list_hidden);

    if (m_article_list_hidden)
        ui->toggleListButton->setText(tr("Show article list"));
    else
        ui->toggleListButton->setText(tr("Hide article list"));
}
