// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef APPSTORESEARCHER_H
#define APPSTORESEARCHER_H

#include "searcher/searcher.h"

namespace GrandSearch {

class AppStorePackageCache;
class AppStoreHeaderProvider;
class AppStoreSearcher : public Searcher
{
    Q_OBJECT
public:
    explicit AppStoreSearcher(QObject *parent = nullptr);
    ~AppStoreSearcher() override;

    QString name() const override;
    bool isActive() const override;
    bool activate() override;
    ProxyWorker *createWorker() const override;
    bool action(const QString &action, const QString &item) override;

private:
    AppStorePackageCache *m_cache = nullptr;
    AppStoreHeaderProvider *m_headerProvider = nullptr;
};

}

#endif // APPSTORESEARCHER_H
