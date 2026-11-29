function getUser(event) {
    event.preventDefault();
    var xhr = new XMLHttpRequest();
    xhr.onload = function () {
        if (xhr.readyState === 4 && xhr.status === 200) {
            //$("#ajaxContent").html(createTableFromJSON(JSON.parse(xhr.responseText)));
            // window.location.href = 'index.html';
            var responseData = JSON.parse(xhr.responseText);
            if(typeof responseData.property==="undefined"){
                console.log("This is a Pet Owner.");
                window.location.href = 'loggedInPetOwner.html';
            }
            else{
                console.log("This is a Pet Keeper.");
                window.location.href = 'loggedInPetKeeper.html';
            }
        } else if (xhr.status !== 200) {
            $("#ajaxContent").html("User not exists or incorrect password");
        }
    };
    var data = $('#loginForm').serialize();
    xhr.open('POST', '/ServletWithDatabaseConnection2023_2024_Maven_war_exploded/loginUser?'+data);
    xhr.setRequestHeader('Content-type','application/x-www-form-urlencoded');
    xhr.send();
}

function isLoggedIn() {
    var xhr = new XMLHttpRequest();
    xhr.onload = function () {
        if (xhr.readyState === 4 && xhr.status === 200) {
            var responseData = JSON.parse(xhr.responseText);
            // console.log("Welcome again", responseData.username);
            if(typeof responseData.property==="undefined"){
                console.log("This is a Pet Owner.");
                window.location.href = 'loggedInPetOwner.html';
            }
            else{
                console.log("This is a Pet Keeper.");
                window.location.href = 'loggedInPetKeeper.html';
            }
        } else if (xhr.status !== 200) {
            console.log("Error with status code:", xhr.status);
        }
    };
    xhr.open('GET', '/ServletWithDatabaseConnection2023_2024_Maven_war_exploded/loginUser');
    xhr.send();
}

// function logoutUser() {
//     var xhr = new XMLHttpRequest();
//     xhr.onload = function () {
//         if (xhr.readyState === 4 && xhr.status === 200) {
//             window.location.href = 'index.html';
//         } else if (xhr.status !== 200) {
//             console.error("Logout failed");
//         }
//     };
//     xhr.open('POST', '/ServletWithDatabaseConnection2023_2024_Maven_war_exploded/logoutUser');
//     xhr.send();
// }