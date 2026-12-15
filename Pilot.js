// Physical IL -> US pairs for the stock Israeli layout.
// Use independent word evidence before committing a reversible edit.
// The bundled table contains biased, quantized log likelihood ratios.
.import "Model.js" as Model

function map(text, inverse) {
    const from = inverse ? Model.us + "'" : Model.il + ","
    const to = inverse ? Model.il + "," : Model.us + "'"
    let result = ""
    for (let c of text) {
        const i = from.indexOf(c)
        result += i < 0 ? c : to[i]
    }
    return result
}

function score(word) {
    const n = Model.il.length + 1
    let context = 0, result = 0
    for (let c of word) {
        const index = Model.il.indexOf(c) + 1
        if (!index) return -Infinity
        const slot = context*n + index
        result += parseInt(Model.weights.slice(slot*2, slot*2+2), 16) - 127
        context = slot % (n*n)
    }
    return result/12
}

// These frequent Hebrew words can score as English on the same keys.
// Protect them even when an English sentence follows immediately.
function boundary(word, first) {
    return (first && /^(אם|כן|גם|יש|ועוד|וגם)$/.test(word)) || score(word) <= 0
}

function candidate(text) {
    let total = 0, letters = 0, strong = 0
    for (let word of text.split(" ")) {
        const value = score(word)
        total += value
        letters += word.length
        if (word.length >= 2 && value >= 3) strong++
    }
    const ready = strong >= 2 && letters >= 7 && total >= 20
    return { ready, warn: letters >= 6 && total >= 12 }
}
