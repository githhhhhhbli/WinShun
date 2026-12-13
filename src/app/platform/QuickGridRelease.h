#pragma once

#include "Release.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>

namespace ws::quickGridRelease {
inline constexpr auto kPage = "https://github.com/githhhhhhbli/WinShun/releases";
inline constexpr auto kFeed = "https://api.github.com/repos/githhhhhhbli/WinShun/releases/latest";
inline constexpr auto kAssetPrefix = "https://github.com/githhhhhhbli/WinShun/releases/download/";

// GitHub returns all assets; the existing updater expects exactly one
// verified package. Do not accept a package from another repository.
inline QByteArray feedBody(const QByteArray& body, bool portable)
{
    using namespace Qt::StringLiterals;
    auto result = QJsonDocument::fromJson(body).object();
    const QString tag = result.value(u"tag_name"_s).toString();
    static const QRegularExpression releaseTag(u"^v[0-9]+\\.[0-9]+\\.[0-9]+$"_s);
    if (!releaseTag.match(tag).hasMatch() || result.value(u"draft"_s).toBool()
        || result.value(u"prerelease"_s).toBool())
        return {};
    const QString name = u"WinShun-"_s + tag.mid(1)
        + (portable ? u"-x64-portable.zip"_s : u"-x64-setup.exe"_s);
    const QString url = QString::fromLatin1(quickGridRelease::kAssetPrefix) + tag + u'/' + name;
    QJsonArray packages;
    for (const QJsonValue& value : result.value(u"assets"_s).toArray()) {
        auto item = value.toObject();
        if (item.value(u"name"_s).toString() == name && item.value(u"browser_download_url"_s).toString() == url) {
            item.remove(u"mirrors"_s);
            packages.append(item);
        }
    }
    result.insert(u"assets"_s, packages);
    result.insert(u"html_url"_s, QString::fromLatin1(quickGridRelease::kPage) + u"/tag/"_s + tag);
    const QByteArray selected = QJsonDocument(result).toJson(QJsonDocument::Compact);
    const auto info = release::parse(selected);
    return info && release::packageAsset(*info, portable ? release::Package::Portable : release::Package::Setup)
        ? selected : QByteArray();
}

} // namespace ws::quickGridRelease
