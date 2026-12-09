import { chooseLanguage } from "./i18n/locale.ts";
import { renderApp } from "./presentation/view/app_view.ts";
import { buildAppScreen } from "./presentation/viewModel/app_view_model.ts";

const language = chooseLanguage(navigator.language);
renderApp(document.getElementById("app")!, buildAppScreen(language));
