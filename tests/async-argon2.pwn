#define SSI_TESTS
#define SSI_TEST_EXIT

#include <open.mp>
#include <SSI_Extra\async-argon2>
#include <SSI\test>

/**
 * Needs the async_crypto plugin.
 */

#define BURST (20)

static
    gHash[SSI_ARGON2_HASH_LENGTH],
    gRight
;

Check(const hash[]) {
    if (await Argon2_CheckAsync("secret", hash) == 0) {
        return;
    }

    if (++gRight == BURST) {
        Test_Done();
    }
}

test HashesAndChecks() {
    new
        hash[SSI_ARGON2_HASH_LENGTH]
    ;

    Test_Async(10000);

    new const
        first = await_str(hash) Argon2_HashAsync("secret")
    ;

    ASSERT_EQ(first, '$');
    ASSERT_EQ(strcmp(hash, "$argon2id$v=19$m=19456,t=2,p=1$", false, 31), 0);
    strcopy(gHash, hash);

    new const
        right = await Argon2_CheckAsync("secret", hash),
        wrong = await Argon2_CheckAsync("nope", hash)
    ;

    ASSERT_EQ(right, 1);
    ASSERT_EQ(wrong, 0);
    Test_Done();
}

test BrokenHashNeverMatches() {
    Test_Async(5000);

    new const
        match = await Argon2_CheckAsync("secret", "not a hash")
    ;

    ASSERT_EQ(match, 0);
    Test_Done();
}

test RefusedCostsAnswerAtOnce() {
    new const
        AsyncTask:asyncTask = Argon2_HashAsync("secret", 100)
    ;

    ASSERT(AsyncTask_IsDone(asyncTask));
    ASSERT_EQ(AsyncTask_Result(asyncTask), 0);
}

test EveryCheckOfABurstAnswers() {
    Test_Async(20000);

    for (new i; i != BURST; ++i) {
        Check(gHash);
    }

    ASSERT_EQ(AsyncTask_Waiting(), BURST);
}

test NothingIsLeft() {
    ASSERT_EQ(AsyncTask_Waiting(), 0);
}

main() {
}
