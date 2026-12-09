pub fn select<'a, Value>(
    values: &'a [Value],
    indexes: &'a [u32],
) -> impl Iterator<Item = &'a Value> {
    indexes.iter().filter_map(|index| values.get(usize::try_from(*index).ok()?))
}
