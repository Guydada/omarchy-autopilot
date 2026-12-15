// Physical IL -> US pairs for the stock Israeli layout.
// Use independent word evidence before committing a reversible edit.
// The bundled table contains biased, quantized log likelihood ratios.
.import "Model.js" as Model
.import "Openings.js" as Openings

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

// Keep whitespace offsets intact. Wait for a whole word before deciding
// whether a leading Hebrew token belongs to the English phrase.
function context(text) {
    const rules = Openings.rules
    const words = text.split(" ")
    let start = 0, offset = 0
    for (let i = 0; i < words.length-1; ++i) {
        const word = words[i]
        if (!word.length && offset === start) start++
        if (word.length) {
            const first = start === offset
            const key = map(word,false)
            const value = score(word)
            if ((first || value <= 0) && Object.prototype.hasOwnProperty.call(rules.follow,key)) {
                let next = i+1
                while (next < words.length && !words[next]) next++
                if (next+1 >= words.length) return {start, waiting:true}
                if (!rules.follow[key].includes(map(words[next],false))) start = offset+word.length+1
            } else if (!rules.soft.includes(key) && ((first && rules.protect.includes(word)) || value <= 0)) {
                start = offset+word.length+1
            }
        }
        offset += word.length+1
    }
    return {start, waiting:false}
}

function candidate(text) {
    let total = 0, letters = 0, strong = 0
    for (let word of text.split(" ")) {
        const value = score(word)
        if (value <= 0 && word.length) { total = letters = strong = 0; continue }
        total += value
        letters += word.length
        if (word.length >= 2 && value >= 3) strong++
    }
    const ready = strong >= 2 && letters >= 7 && total >= 20
    return { ready, warn: letters >= 6 && total >= 12 }
}
