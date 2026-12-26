#pragma once

namespace Main {
class Session;
}

namespace Ui {
class VerticalLayout;
}

namespace Info::Profile {

void AddWalletCard(
	not_null<Ui::VerticalLayout*> layout,
	not_null<Main::Session*> session);

}
