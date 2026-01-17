#![allow(non_snake_case)] // optional, if you want C-style names

use std::os::raw::{c_char, c_int};

#[unsafe(no_mangle)]
pub extern "C" fn loadModel(_path: *const c_char) -> c_int {
    0
}


#[unsafe(no_mangle)]
pub extern "C" fn infer(_input: *const f32, _inputLength: usize, _output: *mut f32, _outputLength: usize) -> c_int {
    0
}

#[unsafe(no_mangle)]
pub extern "C" fn forwardPass(input: &[f32:3]) -> [f32;2] {
    // 3 -> 6
    let mut hidden = [0.0f32;6];
    for i in 0..6 {
        let mut sum = 0.0;
        for j in 0..3 {
            sum += input[j] * 0.1; // pretend weight
        }
        sum += 0.5; // pretend bias
        hidden[i] = sum.max(0.0); // ReLU
    }

    // 6 -> 2
    let mut outer = [0.0f32;2];
    for i in 0..6 {
        let mut sum = 0.0;
        for j in 0..2 {
            sum += hidden[j] * 0.1; // pretend weight
        }
        sum += 0.5; // pretend bia
        outer[i] = sum.max(0.0); // ReLU
    }

    outer
}

#[unsafe(no_mangle)]
pub extern "C" fn freeModel() {
    
}