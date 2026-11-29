/**!!Global Variables!!**/
let weakPass=true;  //Initialize with true so a blank password at first won't work.
let lat;
let lon;
let emailDup=false;
let usernameDup=false;

/**!!Listeners!!**/
document.getElementById('submitButton').addEventListener('click', function(event) {
    if(!passwordCheck() || weakPass || !CheckPetKeeperStuff() || usernameDup || emailDup){
        event.preventDefault();
        return;
    }
    //event.preventDefault();
    RegisterPOST();
});

document.getElementById("type").addEventListener("change", togglePetKeeperFields);
document.getElementById("petAccommodation").addEventListener("change", handleAccommodationChange);

document.getElementById("country").addEventListener("change", resetMap);
document.getElementById("city").addEventListener("change", resetMap);
document.getElementById("address").addEventListener("change", resetMap);

document.getElementById("showMap").addEventListener("click", createMap);
document.getElementById("verifyLocation").addEventListener("click", verifyLocation);

/**!!Functions!!**/
function toggleVisibility(password,confirmPassword) {
    const passwordInput = document.getElementById(password);
    const confirmPasswordInput = document.getElementById(confirmPassword);
    if (passwordInput.type === "password") {
        passwordInput.type = "text";
    } else {
        passwordInput.type = "password";
    }

    if (confirmPasswordInput.type === "password") {
        confirmPasswordInput.type = "text";
    } else {
        confirmPasswordInput.type = "password";
    }
}

function passwordCheck() {
    const password = document.getElementById('password').value;
    const confirmPassword = document.getElementById('confirmPassword').value;
    const passwordError = document.getElementById('errorMsg');

    if (password !== confirmPassword) {
        passwordError.textContent='Passwords do not match!';
        passwordError.style.visibility='visible';
        return false;
    }
    else{
        passwordError.style.visibility='hidden';
        return true;
    }
}

function checkPasswordStrength() {
    const password = document.getElementById('password').value;
    const message = document.getElementById('passStrengthMsg');
    const prohibitedWords = ['cat', 'dog', 'gata', 'skulos'];
    let strongRegex = new RegExp('(?=.*[a-z])(?=.*[A-Z])(?=.*[0-9])(?=.*[!@#\$%\^&\*])');

    for (let word of prohibitedWords) {
        if (password.includes(word)) {
            message.innerText = 'Password contains a prohibited sequence.';
            message.style.color='crimson';
            message.style.visibility='visible';
            weakPass=true;
            return;
        }
    }

    let totalDigits=0;
    for(let i=0; i<password.length; i++){
        for(let j=0; j<10; j++){
            if(password.charAt(i)===j.toString()){
                totalDigits++;
                break;
            }
        }
    }
    if(totalDigits>=password.length/2){
        message.innerText = 'Weak Password.';
        message.style.color='crimson';
        message.style.visibility='visible';
        weakPass=true;
        return;
    }


    if(strongRegex.test(password)){
        message.innerText = 'Strong Password.';
        message.style.visibility='visible';
        message.style.color='green';
        weakPass=false;
        return;
    }

    message.innerText = 'Medium password.';
    message.style.visibility='visible';
    message.style.color='gray';
    weakPass=false;
}

function togglePetKeeperFields() {
    const userType = this.value;
    const petKeeperFields = document.getElementById("petKeeperFields");

    // Toggle Pet Keeper fields
    if(userType==="Pet Keeper"){
        petKeeperFields.style.display= "block";
    }
    else{
        petKeeperFields.style.display= "none";
    }
}

function handleAccommodationChange() {
    const petAccommodation = document.getElementById("petAccommodation");
    const catKeeper = document.getElementById("catKeeper");
    const catPrice = document.getElementById("catPriceWindow");

    if (petAccommodation.value === "Outdoor") {
        catKeeper.checked = false;
        document.getElementById('catPrice').value='0';
        catKeeper.disabled = true;
        catPrice.style.display = "none";
    } else {
        catKeeper.disabled = false;
        document.getElementById('catPrice').value='8';
        catPrice.style.display = "block";
    }
}

    function CheckPetKeeperStuff(){
    const catKeeper = document.getElementById("catKeeper").checked;
    const dogKeeper = document.getElementById("dogKeeper").checked;
    const catPrice = document.getElementById("catPrice");
    const dogPrice = document.getElementById("dogPrice");

    //Check if at least one hosting option is selected when user is a Pet Keeper
    const userType = document.getElementById("type").value;
    if (userType === "Pet Keeper" && !catKeeper && !dogKeeper) {
        return false;
    }

    //Check if cat price is filled when cat hosting is selected
    if (catKeeper && !catPrice.value) {
        return false;
    }

    //Check if dog price is filled when dog hosting is selected
    if (dogKeeper && !dogPrice.value) {
        return false;
    }
    return true;
}

async function verifyLocation() {
    const encodedAddress = encodeURIComponent(document.getElementById("address").value);
    const encodedCity = encodeURIComponent(document.getElementById("city").value);
    const encodedCountry = encodeURIComponent(document.getElementById("country").value);
    const message = document.getElementById("locationMessage");

    const options = {
        method: 'GET',
        url: 'https://forward-reverse-geocoding.p.rapidapi.com/v1/forward',
        params: {
            format: 'json',
            //street: encodedAddress,
            street: document.getElementById("address").value,
            city: encodedCity,
            country: encodedCountry,
            'accept-language': 'en',
            polygon_threshold: '0.0'
        },
        headers: {
            'X-RapidAPI-Key': 'e74ef35b8bmshae0f4a60bb0f667p13c513jsn2576b6b18254',
            'X-RapidAPI-Host': 'forward-reverse-geocoding.p.rapidapi.com'
        }
    };

    try {
        const response = await axios.request(options);
        const result = response.data;

        if (result && result.length > 0) {
            const location = result[0];
            if (location.display_name.includes("Heraklion") && location.display_name.includes("Crete")) {
                message.textContent = "Location verified in Heraklion, Crete.";
                lon = location.lon;
                lat = location.lat;
                document.getElementById("showMap").disabled = false;
            } else {
                message.textContent = "Service is only available in Heraklion, Crete.";
                document.getElementById("showMap").disabled = true;
            }
        } else {
            message.textContent = "Location not found. Please check your address.";
            document.getElementById("showMap").disabled = true;
        }
    } catch (error) {
        document.getElementById("showMap").disabled = true;
        message.textContent = "An error occurred while verifying the location.";
    }
}

function createMap() {
    //Remove previous map instances if any
    document.getElementById('map').innerHTML = "";

    const transformedCoords = ol.proj.transform([lon, lat], 'EPSG:4326', 'EPSG:3857');

    //Create the map
    const map = new ol.Map({
        target: 'map',
        layers: [
            new ol.layer.Tile({
                source: new ol.source.OSM()
            })
        ],
        view: new ol.View({
            center: transformedCoords,
            zoom: 10
        })
    });

    const marker = new ol.Feature({
        geometry: new ol.geom.Point(transformedCoords)
    });

    //Make Vector source
    const vectorSource = new ol.source.Vector({
        features: [marker]
    });

    //Make Vector layer
    const markerVectorLayer = new ol.layer.Vector({
        source: vectorSource,
    });

    //Add Vector layer to map
    map.addLayer(markerVectorLayer);
    document.getElementById("map").style.height = '200px';
    document.getElementById("map").style.width = '200px';
}

function resetMap() {
    document.getElementById('map').innerHTML = "";
    document.getElementById('map').style.height = '0';
    document.getElementById('map').style.width = '0';
    document.getElementById('showMap').disabled = true;
}

function getSelectedGenderValue() {
    let radios = document.getElementsByName('gender');
    for (let i = 0; i < radios.length; i++) {
        if (radios[i].checked) {
            return radios[i].value;
        }
    }
    return null;
}

function RegisterPOST() {
    var xhr = new XMLHttpRequest();
    var url;
    if(document.getElementById("type").selectedIndex===0) {
        url="/ServletWithDatabaseConnection2023_2024_Maven_war_exploded/GetPetOwner";
    }
    else{
        url="/ServletWithDatabaseConnection2023_2024_Maven_war_exploded/GetPetKeeper";
    }
    xhr.open("POST", url);
    xhr.setRequestHeader("Content-Type", "application/json");

    xhr.onreadystatechange = function () {
        if (xhr.readyState === 4 && xhr.status === 200) {
            console.log(xhr.responseText);
            alert("Registration complete!");
            window.location.href = 'index.html';
        }
    };
    var jsonData;
    if(document.getElementById("type").selectedIndex===0){
        jsonData = JSON.stringify({
            "username": document.getElementById('username').value,
            "password": document.getElementById('password').value,
            "email": document.getElementById('email').value,
            "firstname": document.getElementById('firstname').value,
            "lastname": document.getElementById('lastname').value,
            "birthdate": document.getElementById('birthdate').value,
            "gender": getSelectedGenderValue(),
            "job": document.getElementById('job').value,
            "country": document.getElementById('country').value,
            "city": document.getElementById('city').value,
            "address": document.getElementById('address').value,
            "lat": lat,
            "lon": lon,
            "telephone": document.getElementById('telephone').value,
            "personalpage": document.getElementById('personalpage').value
        });
    }
    else{
        jsonData = JSON.stringify({
            "username": document.getElementById('username').value,
            "password": document.getElementById('password').value,
            "email": document.getElementById('email').value,
            "firstname": document.getElementById('firstname').value,
            "lastname": document.getElementById('lastname').value,
            "birthdate": document.getElementById('birthdate').value,
            "gender": getSelectedGenderValue(),
            "job": document.getElementById('job').value,
            "country": document.getElementById('country').value,
            "city": document.getElementById('city').value,
            "address": document.getElementById('address').value,
            "lat": lat,
            "lon": lon,
            "telephone": document.getElementById('telephone').value,
            "personalpage": document.getElementById('personalpage').value,
            "property": document.getElementById('petAccommodation').value,
            "propertydescription": document.getElementById('propertyDescription').value,
            "catkeeper": document.getElementById('catKeeper').checked,
            "dogkeeper": document.getElementById('dogKeeper').checked,
            // "dogprice": document.getElementById('dogPrice').value,
            "dogprice": (document.getElementById('dogKeeper').checked?document.getElementById('dogPrice').value:0),
            // "catprice": document.getElementById('catPrice').value
            "catprice": (document.getElementById('catKeeper').checked?document.getElementById('catPrice').value:0)
        });
    }

    xhr.send(jsonData);
}

function checkUsername(){
    var xhr = new XMLHttpRequest();
    xhr.open('POST', '/ServletWithDatabaseConnection2023_2024_Maven_war_exploded/checkUsername');
    xhr.setRequestHeader('Content-Type', 'application/json');
    xhr.onreadystatechange = function () {
        if (xhr.readyState === 4 && xhr.status === 200) {
            console.log(xhr.responseText);
            usernameDup=false;
        }
        else if(xhr.readyState===4 && xhr.status===403){
            console.log(xhr.responseText);
            usernameDup=true;
            alert('Username is already taken!');
        }
    };
    var data = JSON.stringify({
        "username": document.getElementById('username').value
    });
    xhr.send(data);
}

function checkEmail(){
    var xhr = new XMLHttpRequest();
    xhr.open('POST', '/ServletWithDatabaseConnection2023_2024_Maven_war_exploded/checkEmail');
    xhr.setRequestHeader('Content-Type', 'application/json');
    xhr.onreadystatechange = function () {
        if (xhr.readyState === 4 && xhr.status === 200) {
            console.log(xhr.responseText);
            emailDup=false;
        }
        else if(xhr.readyState===4 && xhr.status===403){
            console.log(xhr.responseText);
            emailDup=true;
            alert('Email is already taken!');
        }
    };
    var data = JSON.stringify({
        "email": document.getElementById('email').value
    });
    xhr.send(data);
}

