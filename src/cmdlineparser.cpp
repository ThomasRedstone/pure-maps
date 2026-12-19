#include "cmdlineparser.h"

#include "commander.h"

#include <QCoreApplication>
#include <QRegularExpression>
#include <QUrl>
#include <QUrlQuery>

#include <iostream>

#include <QDebug>

CmdLineParser *CmdLineParser::s_instance = nullptr;

// Routing on request: geo:lat,lon?navigate=true (with an optional q=label)
// finds a route to the point instead of only showing it. Builds with
// GEO_URI_NAVIGATE do this for every geo: coordinate URI unless it says
// navigate=false. Returns false, leaving the URI to the usual handling,
// when no route is asked for.
static bool navigateToGeoUri(const QString &location)
{
  static const QRegularExpression re("^ *geo:(-?[\\d.]+),(-?[\\d.]+)(?:;[^?]*)?(?:\\?(.*))? *$");
  const QRegularExpressionMatch match = re.match(location);
  if (!match.hasMatch()) return false;

  QString rawQuery = match.captured(3);
  rawQuery.replace('+', ' '); // form encoding: a literal + arrives as %2B
  const QUrlQuery query(rawQuery);
  const QString navigate = query.queryItemValue("navigate").toLower();
  bool wanted = (navigate == "true" || navigate == "1");
#ifdef GEO_URI_NAVIGATE
  wanted = wanted || navigate.isEmpty();
#endif
  if (!wanted) return false;

  bool latOk = false, lonOk = false;
  const double lat = match.captured(1).toDouble(&latOk);
  const double lon = match.captured(2).toDouble(&lonOk);
  if (!latOk || !lonOk) return false;
  const QString label = query.queryItemValue("q", QUrl::FullyDecoded);
  // geo:0,0?q=... is the Android form of a search, not a destination
  if (lat == 0 && lon == 0 && !label.isEmpty()) return false;

  Commander::instance()->navigate(label, lat, lon, false);
  return true;
}

CmdLineParser::CmdLineParser(QObject *parent) : QObject(parent)
{
  m_parser.setApplicationDescription("Pure Maps");
  const QCommandLineOption help(QStringList() << "h" << "help",
                                QCoreApplication::translate("", "Displays help on commandline options."));
  const QCommandLineOption version(QStringList() << "v" << "version",
                                   QCoreApplication::translate("", "Displays version information."));
  m_parser.addOption(help);
  m_parser.addOption(version);
  m_parser.addPositionalArgument("location", QCoreApplication::translate("", "Show location given by geo:latitude,longitude URI or perform search."));
}

CmdLineParser* CmdLineParser::instance()
{
  if (!s_instance) s_instance = new CmdLineParser();
  return s_instance;
}

bool CmdLineParser::parse(const QStringList &arguments)
{
  bool r = m_parser.parse(arguments);

  if (m_parser.isSet("help"))
    {
      std::cout << m_parser.helpText().toStdString().c_str() << std::endl;
      return false;
    }

  if (m_parser.isSet("version"))
    {
      std::cout << "Pure Maps " APP_VERSION << std::endl;
      return false;
    }

  if (!r)
    {
      std::cout << m_parser.errorText().toStdString().c_str() << std::endl;
      return false;
    }

  return r;
}

void CmdLineParser::process()
{
  const QStringList args = m_parser.positionalArguments();
  if (args.length() > 0)
    {
      // either geo: URI or search string
      QString location = args[0];
      if (navigateToGeoUri(location)) return;
      QRegularExpression re("^ *geo:(-?[\\d.]+),(-?[\\d.]+) *$");
      QRegularExpressionMatch match = re.match(location);
      bool parsed = false;
      if (match.hasMatch())
        {
          bool isGeo = true;
          bool ok = true;
          double lat = match.captured(1).toDouble(&ok); isGeo = isGeo && ok;
          double lon = match.captured(2).toDouble(&ok); isGeo = isGeo && ok;
          if (isGeo)
            {
              Commander::instance()->showPoi(QStringLiteral(), lat, lon);
              parsed = true;
            }
        }

      if (!parsed)
        {
          // check if it is geo: with Android extensions
          // described in https://en.wikipedia.org/wiki/Geo_URI_scheme
          if (location.startsWith("geo:"))
            {
              QUrl url(location);
              QUrlQuery query(url.query());
              QString query_item = query.queryItemValue("q", QUrl::FullyDecoded);
              if (!query_item.isEmpty())
                {
                  Commander::instance()->search(query_item.replace(",", ", "));
                  parsed = true;
                }
            }
        }

      if (!parsed)
        Commander::instance()->search(location);
    }
}
