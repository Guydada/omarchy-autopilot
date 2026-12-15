// Local prompt grammar shared by the panel and scripts/ime.
// Neutral interjections can stay in a phrase but never establish confidence.
// Ambiguous Hebrew words need a complete matching continuation before inclusion.
const rules = {
    "soft": ["oh", "hey"],
    "protect": ["כן", "יש", "ועוד", "וגם"],
    "follow": {
        "do": ["i", "you", "we", "they", "not", "this", "that", "it", "the"],
        "to": ["be", "do", "get", "make", "see", "use", "the", "a", "an", "my", "your", "me", "you"],
        "go": ["to", "back", "ahead", "on", "with", "for", "through", "over", "into"]
    }
}
