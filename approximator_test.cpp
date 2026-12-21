// Tests all classes and dialogs, used to measure the code coverage
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Weffc++"
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

#include <QApplication>
#include <QDoubleSpinBox>
#include <QKeyEvent>
#include <QPushButton>
#include <QSpinBox>
#include <QTimer>

#include "approximator.h"
#include "exceptionnoextrapolation.h"
#include "qttestapproximatormenudialog.h"
#include "qttestapproximatorxymaindialog.h"
#include "testapproximatormenudialog.h"
#pragma GCC diagnostic pop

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

void test_approximator()
{
  ribi::Approximator<double,int> a;
  a.Add(1.0, 10);
  a.Add(2.0, 20);
  check(a.Approximate(1.5) == 15, "Approximate between two points");
  a.Add(4.0, 40);
  check(a.Approximate(3.0) == 30, "Approximate between other points");
  check(a.Approximate(2.0) == 20, "Approximate at a known point");
  check(a.GetMin() == 1.0, "GetMin");
  check(a.GetMax() == 4.0, "GetMax");
  check(!a.CanAdd(2.0, 20), "Cannot add a known key");
  check(a.CanAdd(5.0, 50), "Can add a new key");
  check(a.Get().size() == 3, "Get");
  check(!ribi::Approximator<>::GetVersion().empty(), "GetVersion");
  check(!ribi::Approximator<>::GetVersionHistory().empty(), "GetVersionHistory");
  try
  {
    a.Approximate(0.0);
    check(false, "Approximate below the range must throw");
  }
  catch (const ribi::ExceptionNoExtrapolation<double>& e)
  {
    check(e.IsBelowMin(), "IsBelowMin");
    check(!e.IsAboveMax(), "IsAboveMax");
    check(std::string(e.what()).find("out of range") != std::string::npos, "what");
  }
  try
  {
    a.Approximate(10.0);
    check(false, "Approximate above the range must throw");
  }
  catch (const ribi::ExceptionNoExtrapolation<double>& e)
  {
    check(e.IsAboveMax(), "IsAboveMax");
  }
}

void test_exception()
{
  const ribi::ExceptionNoExtrapolation<int> e(42);
  check(!e.IsAboveMax(), "Exception without range is not above max");
  check(!e.IsBelowMin(), "Exception without range is not below min");
  check(std::string(e.what()).find("42") != std::string::npos, "Exception message");
}

void test_menu_dialog()
{
  ribi::tapx::MenuDialog d;
  for (const std::string arg: {"--about", "--help", "--history", "--licence", "--version"})
  {
    check(d.Execute( {"Approximator", arg} ) == 0, "Command-line argument " + arg);
  }
  check(d.Execute( {"Approximator"} ) == 0, "Run without arguments");
  check(!d.GetVersion().empty(), "MenuDialog::GetVersion");
  check(!d.GetVersionHistory().empty(), "MenuDialog::GetVersionHistory");
}

/// Close every modal dialog regularly, so that a modal dialog does not block the test
void close_modal_dialogs_regularly()
{
  QTimer * const timer = new QTimer(qApp);
  QObject::connect(timer, &QTimer::timeout, []()
    {
      if (QWidget * const w = QApplication::activeModalWidget()) { w->close(); }
    }
  );
  timer->start(100);
}

void test_qt_menu_dialog()
{
  ribi::tapx::QtMenuDialog d;
  d.show();
  d.findChild<QPushButton*>("button_about")->click();
  d.findChild<QPushButton*>("button_start_xy")->click();
  {
    QKeyEvent e(QEvent::KeyPress, Qt::Key_A, Qt::NoModifier);
    QApplication::sendEvent(&d, &e);
    check(d.isVisible(), "Another key does not close the menu");
  }
  {
    QKeyEvent e(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
    QApplication::sendEvent(&d, &e);
    check(!d.isVisible(), "Escape closes the menu");
  }
  d.show();
  d.findChild<QPushButton*>("button_quit")->click();
  check(!d.isVisible(), "Quit closes the menu");
}

void test_qt_xy_main_dialog()
{
  ribi::tapx::QtXyMainDialog d;
  QSpinBox * const box_x = d.findChild<QSpinBox*>("box_int_x");
  QDoubleSpinBox * const box_y = d.findChild<QDoubleSpinBox*>("box_double_y");
  QPushButton * const button = d.findChild<QPushButton*>("button");
  box_x->setValue(1);
  box_y->setValue(1.5);
  check(button->isEnabled(), "Can add a new point");
  button->click();
  box_y->setValue(2.5);
  check(!button->isEnabled(), "Cannot add a point at a known x");
  box_x->setValue(2);
  check(button->isEnabled(), "Can add a point at a new x");
}

} //~namespace

int main(int argc, char * argv[])
{
  test_approximator();
  test_exception();
  test_menu_dialog();

  QApplication app(argc, argv);
  close_modal_dialogs_regularly();
  test_qt_menu_dialog();
  test_qt_xy_main_dialog();

  if (n_errors != 0)
  {
    std::cerr << n_errors << " test(s) failed\n";
    return EXIT_FAILURE;
  }
  std::cout << "All tests passed\n";
  return EXIT_SUCCESS;
}
