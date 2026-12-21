// Tests all classes and dialogs, used to measure the code coverage
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include <QApplication>
#include <QImage>
#include <QKeyEvent>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTimer>

#include "qtstaircasecardcreatormaindialog.h"
#include "qtstaircasecardcreatormenudialog.h"
#include "staircasecard.h"
#include "staircasecardcolumn.h"
#include "staircasecardcreatormenudialog.h"
#include "textcanvas.h"

namespace {

int n_errors = 0;

void check(const bool condition, const std::string& description)
{
  if (!condition)
  {
    std::cerr << "Test failed: " << description << '\n';
    ++n_errors;
  }
}

using namespace ribi::scc;

void test_column()
{
  const Column a(3,2);
  check(a.GetMax() == 5, "Column(3,2) has 5 pieces");
  check(a.ToStr() == "vvvhh", "Column(3,2) as string");
  check(a.GetOrientation(0) == Orientation::vertical, "First piece is vertical");
  check(a.GetOrientation(4) == Orientation::horizontal, "Last piece is horizontal");

  const Column b({ 1,1,2,1 });
  check(b.ToStr() == "vhvvh", "Column from lengths as string");

  Column c(b);
  c.Swap(0,1);
  check(c.ToStr() == "hvvvh", "Swap two pieces");

  Column d(5,5);
  d.Shuffle();
  check(d.GetMax() == 10, "Shuffle keeps the number of pieces");
  check(d.GetOrientation(0) == Orientation::vertical, "Shuffle keeps the first piece");
  check(d.GetOrientation(9) == Orientation::horizontal, "Shuffle keeps the last piece");
}

void test_staircase_card()
{
  const auto card = StaircaseCard::GetTest(0);
  check(card->RateAesthetics() > 0, "Test card has an aesthetic rating");
  {
    std::stringstream s;
    s << card->ToTextCanvasCompact();
    check(s.str().find("vhvvh") != std::string::npos, "Compact text canvas shows columns");
  }
  {
    const ribi::TextCanvas canvas{card->ToTextCanvas()};
    check(canvas.GetWidth() == 11, "Text canvas width");
    check(canvas.GetHeight() == 9, "Text canvas height");
  }
  {
    const auto image = card->ToImage();
    check(image->width() == 11, "Image width");
    check(image->height() == 9, "Image height");
  }
  try
  {
    StaircaseCard::GetTest(1);
    check(false, "Unknown test index must throw");
  }
  catch (const std::logic_error&)
  {
    // OK
  }

  const std::vector<int> m{ColumnToMap(Column(2,2))};
  check(m == std::vector<int>({1,2,-1,-2}), "ColumnToMap");
  check(CreateGrid(3,5).size() == 3, "CreateGrid");

  {
    // Columns with different patterns, so that a card has both
    // horizontal and vertical lines and aesthetics can be improved
    const std::vector<Column> columns {
      Column(4,4),
      Column({1,1,1,1,1,1,1,1}),
      Column({2,2,2,2}),
      Column({1,3,3,1}),
      Column({3,1,1,3}),
      Column(4,4)
    };
    StaircaseCard diverse_card(columns);
    const std::string before{diverse_card.ToTextCanvas().ToString()};
    check(before.find('-') != std::string::npos, "Diverse card has horizontal lines");
    check(before.find('|') != std::string::npos, "Diverse card has vertical lines");
    diverse_card.ShuffleAesthetic();
    check(diverse_card.RateAesthetics() > 0, "Diverse card has a rating");
  }
  for (int seed=0; seed!=10; ++seed)
  {
    std::srand(seed);
    StaircaseCard random_card(8,10);
    random_card.Shuffle();
    random_card.ShuffleAesthetic();
    std::stringstream s;
    s << random_card.ToTextCanvas();
    check(!s.str().empty(), "Random card can be drawn");
  }
}

void test_menu_dialog()
{
  MenuDialog d;
  check(!d.GetVersion().empty(), "Version");
  check(!d.GetVersionHistory().empty(), "Version history");
  check(d.ExecuteSpecific({"StaircaseCardCreatorConsole"}) == 0, "Console run");
}

void close_modal_dialogs_regularly()
{
  QTimer * const timer = new QTimer;
  QObject::connect(timer, &QTimer::timeout,
    []()
    {
      if (QWidget * const w = QApplication::activeModalWidget()) { w->close(); }
    }
  );
  timer->start(100);
}

void press_key(QWidget& w, const Qt::Key key)
{
  QKeyEvent e(QEvent::KeyPress, key, Qt::NoModifier);
  QApplication::sendEvent(&w, &e);
}

void test_qt_main_dialog()
{
  QtStaircaseCardCreatorMainDialog d;
  QPlainTextEdit * const text = d.findChild<QPlainTextEdit*>("text");
  check(text && !text->toPlainText().isEmpty(), "Main dialog shows a card");
  d.findChild<QSpinBox*>("box_n_rows")->setValue(12);
  d.findChild<QSpinBox*>("box_n_cols")->setValue(9);
  d.findChild<QSpinBox*>("box_seed")->setValue(42);
  const QString first = text->toPlainText();
  d.findChild<QSpinBox*>("box_seed")->setValue(43);
  d.findChild<QSpinBox*>("box_seed")->setValue(42);
  check(text->toPlainText() == first, "Same seed gives the same card");
}

void test_qt_menu_dialog()
{
  QtStaircaseCardCreatorMenuDialog d;
  d.show();
  d.findChild<QPushButton*>("button_about")->click();
  d.findChild<QPushButton*>("button_start")->click();
  press_key(d, Qt::Key_Escape);
  check(!d.isVisible(), "Escape closes the menu");
  d.show();
  d.findChild<QPushButton*>("button_quit")->click();
  check(!d.isVisible(), "Quit closes the menu");
}

} //~namespace

int main(int argc, char * argv[])
{
  test_column();
  test_staircase_card();
  test_menu_dialog();

  QApplication app(argc, argv);
  close_modal_dialogs_regularly();
  test_qt_main_dialog();
  test_qt_menu_dialog();

  if (n_errors != 0)
  {
    std::cerr << n_errors << " test(s) failed\n";
    return EXIT_FAILURE;
  }
  std::cout << "All tests passed\n";
  return EXIT_SUCCESS;
}
