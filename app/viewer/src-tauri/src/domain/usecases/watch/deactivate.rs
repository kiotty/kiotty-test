use crate::domain::states::app_state::AppState;

pub fn deactivate(state: &mut AppState) {
    state.active = None;
}
