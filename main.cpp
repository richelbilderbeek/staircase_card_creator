



#include <algorithm>
#include <fstream>
#include <iostream>
#include <vector>

#include <QDir>
#include <QFile>
#include <QFileInfoList>

#include "staircasecardcreatormenudialog.h"
#include "fileio.h"


int main(int argc, char* argv[])
{
  assert(argc >= 0);
  assert(argv[0]);
  const std::vector<std::string> args(argv, argv + argc);
  return ribi::scc::MenuDialog().ExecuteSpecific(args);

}
