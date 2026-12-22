use std::collections::BTreeMap;
fn main() {
    let mut count: BTreeMap<String, usize> = BTreeMap::new();
    for w in "the cat and the dog and the bird".split(' ') { *count.entry(w.to_string()).or_default() += 1; }
    for (w, n) in &count { println!("{w}: {n}"); }
    let v: Vec<u64> = (1..=20).filter(|x| x % 3 == 0).map(|x| x * x).collect();
    println!("{:?} {}", v, v.iter().sum::<u64>());
    println!("{:?}", std::panic::catch_unwind(|| { if v.len() > 3 { std::panic::resume_unwind(Box::new(7)) } }).is_err());
}
